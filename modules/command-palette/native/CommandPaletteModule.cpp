// Command Palette: a search box that finds and runs any menu command by
// name. The list is made in logic/Catalog from the catalog module.cmake
// builds from the SDK and from the menu items Illustrator lists; the window
// is ui/command-palette.
//
// From spike S2: native commands run through AIMenuSuite::InvokeMenuAction,
// and the ones without a command-manager entry through
// app.executeMenuCommand, which the window calls. No CEP window opens fast
// enough to open on each use, so the palette window is opened the first
// time it is asked for, then kept loaded and hidden and shown by handle
// (about 50 ms from the shortcut to its first frame). It is not opened at
// startup: a CEP window open all session is one Illustrator has hung with.

#include <ipt/Module.h>
#include <ipt/ModuleContext.h>

#include "logic/Catalog.h"

#include "AICommandManager.h"
#include "AIMenu.h"
#include "IAIUnicodeString.h"

#include <algorithm>
#include <chrono>
#include <deque>
#include <map>
#include <string>
#include <vector>

namespace ipt::command_palette {
extern const char* const kMenuCommandsJson; // made by module.cmake
}

namespace {

namespace cp = ipt::command_palette;
using ipt::Json;

constexpr const char* kWindow = "palette";        // its ui.extensions id
constexpr const char* kTitle = "Command Palette"; // its window's title, the Menu text
constexpr std::size_t kSamples = 20;

double NowMs() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

template <typename T>
T* Acquire(ipt::ModuleContext& ctx, const char* name, int version) {
    return static_cast<T*>(const_cast<void*>(ctx.Host().Suite(name, version)));
}

class CommandPaletteModule final : public ipt::IModule {
public:
    void Register(ipt::ModuleContext& ctx) override {
        menu_ = Acquire<AIMenuSuite>(ctx, kAIMenuSuite, kAIMenuSuiteVersion);
        command_ = Acquire<AICommandManagerSuite>(ctx, kAICommandManagerSuite, kAICommandManagerSuiteVersion);
        natives_ = cp::ParseCatalog(Json::parse(cp::kMenuCommandsJson, nullptr, false));

        ctx.Menus().Add({ .id = "command-palette.show",
                          .anchor = ipt::MenuAnchor::PowerToysSubmenu,
                          .label = "Command Palette",
                          .run = [this, &ctx] { Show(ctx); },
                          .defaultShortcut = ctx.Settings().Get<std::vector<std::string>>("shortcut") });

        auto& b = ctx.Bridge();
        b.Handle("command-palette.commands", [this, &ctx](const Json&) { return CommandsJson(ctx); }, Json::object(),
                 { .bulk = true });
        b.Handle("command-palette.run", [this, &ctx](const Json& p) { return Run(ctx, p.at("id").get<std::string>()); },
                 Json{ { "id", "string" } });
        b.Handle("command-palette.failed", [this](const Json& p) {
            Fail(p.at("id").get<std::string>(), p.value("message", "it did not run"));
            return Json{ { "noted", true } };
        }, Json{ { "id", "string" }, { "message?", "string" } });
        b.Handle("command-palette.show", [this, &ctx](const Json&) {
            Show(ctx);
            return Json{ { "asked", true } };
        });
        b.Handle("command-palette.hide", [this, &ctx](const Json&) { return Json{ { "hidden", Hide(ctx) } }; });
        b.Handle("command-palette.ready", [this, &ctx](const Json&) { return Ready(ctx); });
        b.Handle("command-palette.shown", [this](const Json&) { return Shown(); });
        b.Handle("command-palette.state", [this, &ctx](const Json&) { return StateJson(ctx); });
    }

    void Enable(ipt::ModuleContext& ctx) override {
        if (!menu_ || !command_) {
            ctx.Status().Error("Illustrator did not hand over the menu suites this module needs.");
            return;
        }
        if (natives_.empty()) ctx.Status().Warning("This build has no catalog of Illustrator's own commands; only plug-in menu items are listed.");
        else ctx.Status().Ok();
    }

    void Disable(ipt::ModuleContext& ctx) override {
        pendingShow_ = false;
        Hide(ctx);
    }

private:
    // --- The list ---------------------------------------------------------

    std::vector<cp::MenuItem> ReadItems() const {
        std::vector<cp::MenuItem> out;
        ai::int32 count = 0;
        if (!menu_ || menu_->CountMenuItems(&count) != kNoErr) return out;
        out.reserve(static_cast<std::size_t>(std::max<ai::int32>(count, 0)));
        for (ai::int32 i = 0; i < count; ++i) {
            AIMenuItemHandle h = nullptr;
            if (menu_->GetNthMenuItem(i, &h) != kNoErr || !h) continue;
            cp::MenuItem item;
            const char* key = nullptr;
            if (menu_->GetMenuItemKeyboardShortcutDictionaryKey(h, &key) == kNoErr && key) item.key = key;
            ai::UnicodeString text;
            if (menu_->GetItemText(h, text) == kNoErr) item.text = text.as_UTF8();
            AIMenuGroup group = nullptr;
            const char* groupName = nullptr;
            if (menu_->GetItemMenuGroup(h, &group) == kNoErr && group && menu_->GetMenuGroupName(group, &groupName) == kNoErr &&
                groupName) {
                item.group = groupName;
            }
            ASBoolean enabled = true;
            if (menu_->IsItemEnabled(h, &enabled) == kNoErr) item.enabled = enabled != 0;
            AIBoolean checked = false;
            if (menu_->IsItemChecked(h, &checked) == kNoErr) item.checked = checked != 0;
            out.push_back(std::move(item));
        }
        return out;
    }

    AICommandID CommandId(const std::string& name) {
        if (const auto it = ids_.find(name); it != ids_.end()) return it->second;
        AICommandID id = 0;
        if (!command_ || command_->GetCommandIDFromName(name.c_str(), &id) != kNoErr) id = 0;
        ids_[name] = id;
        return id;
    }

    std::vector<cp::Command> Build(ipt::ModuleContext& ctx) {
        cp::MergeOptions o;
        o.includePlugins = ctx.Settings().Get<bool>("includePluginCommands", true);
        auto list = cp::Merge(natives_, ReadItems(), o);
        // Natives with no menu item of their own take the command manager's
        // label, in Illustrator's language, when it has one.
        for (cp::Command& c : list) {
            if (c.source != cp::Source::Native || c.hasState) continue;
            if (const auto it = labels_.find(c.id); it != labels_.end()) {
                if (!it->second.empty()) c.title = it->second;
                continue;
            }
            std::string label;
            if (const AICommandID id = CommandId(c.key); id && command_) {
                ai::UnicodeString text;
                if (command_->GetCommandLocalizedName(id, text) == kNoErr) label = cp::SplitItemText(text.as_UTF8()).title;
            }
            labels_[c.id] = label;
            if (!label.empty()) c.title = label;
        }
        return list;
    }

    Json CommandsJson(ipt::ModuleContext& ctx) {
        const auto list = Build(ctx);
        // No enabled or checked state: read outside an open menu it is not
        // current (Print reads enabled with no document open), so
        // Illustrator decides when the command runs, and a refusal shows the
        // next time the palette opens.
        Json commands = Json::array();
        for (const cp::Command& c : list) {
            Json row{ { "id", c.id }, { "title", c.title }, { "path", c.path } };
            if (!c.shortcut.empty()) row["shortcut"] = c.shortcut;
            if (c.source != cp::Source::Native) row["source"] = cp::SourceName(c.source);
            commands.push_back(std::move(row));
        }
        Json out{ { "commands", commands },
                  { "recents", Recents(ctx) },
                  { "maxResults", ctx.Settings().Get<int>("maxResults", 12) },
                  { "showShortcuts", ctx.Settings().Get<bool>("showShortcuts", true) } };
        if (!failure_.is_null()) {
            out["failure"] = failure_; // shown once, the next time the palette opens
            failure_ = nullptr;
        }
        return out;
    }

    std::vector<std::string> Recents(ipt::ModuleContext& ctx) const {
        return ctx.State().Get<std::vector<std::string>>("recents");
    }

    // --- Running ------------------------------------------------------------

    void Fail(const std::string& id, const std::string& message) {
        failure_ = Json{ { "id", id }, { "message", message } };
    }

    Json Run(ipt::ModuleContext& ctx, const std::string& id) {
        const auto list = Build(ctx);
        const auto it = std::find_if(list.begin(), list.end(), [&](const cp::Command& c) { return c.id == id; });
        if (it == list.end()) throw ipt::MethodError("unknown", "There is no command \"" + id + "\".", "id");
        const cp::Command c = *it;
        Hide(ctx); // first, so the command meets Illustrator, not the palette

        const auto max = static_cast<std::size_t>(std::clamp(ctx.Settings().Get<int>("recentCount", 8), 0, 30));
        ctx.State().Set("recents", cp::PushRecent(Recents(ctx), c.id, max));

        std::string how;
        if (c.source == cp::Source::PowerToys) {
            how = "powertoys";
            ctx.Tasks().Defer([this, &ctx, c] {
                if (!ctx.Menus().RunItem(c.key)) Fail(c.id, "its module is off");
            });
        } else if (const AICommandID command = CommandId(c.key); command) {
            how = "invoke";
            ctx.Tasks().Defer([this, &ctx, c, command] {
                if (const AIErr error = menu_->InvokeMenuAction(command); error) {
                    Fail(c.id, "Illustrator refused it (error " + std::to_string(error) + ")");
                    ctx.Log().Warn("\"" + c.title + "\" did not run (error " + std::to_string(error) + ")");
                }
            });
        } else {
            how = "script"; // no command-manager entry: the window runs app.executeMenuCommand
        }
        lastRun_ = Json{ { "id", c.id }, { "title", c.title }, { "how", how } };
        ++runs_;
        return Json{ { "how", how }, { "key", c.key }, { "title", c.title } };
    }

    // --- The window -----------------------------------------------------------

    void Show(ipt::ModuleContext& ctx) {
        showAt_ = NowMs();
        if (ctx.Platform().OwnWindowOpen(kTitle)) {
            ctx.Platform().ShowOwnWindow(kTitle, true);
            ctx.Bridge().Emit("command-palette.show", Json::object());
            return;
        }
        // The first time: CEP takes about a second to make the window (S2).
        pendingShow_ = true;
        std::string error;
        if (!ctx.Bridge().OpenWindow(kWindow, &error)) {
            pendingShow_ = false;
            ctx.Log().Error("the palette window did not open: " + error);
        }
    }

    bool Hide(ipt::ModuleContext& ctx) {
        return ctx.Platform().OwnWindowVisible(kTitle) && ctx.Platform().ShowOwnWindow(kTitle, false);
    }

    // The window's page has loaded.
    Json Ready(ipt::ModuleContext& ctx) {
        pendingShow_ = false;
        ctx.Platform().ShowOwnWindow(kTitle, true); // where it belongs, near the top
        return Json{ { "maxResults", ctx.Settings().Get<int>("maxResults", 12) },
                     { "showShortcuts", ctx.Settings().Get<bool>("showShortcuts", true) } };
    }

    // The page's first frame after a show: the time from the shortcut.
    Json Shown() {
        if (showAt_ <= 0) return Json{ { "ms", nullptr } };
        const double ms = NowMs() - showAt_;
        showAt_ = 0;
        samples_.push_back(ms);
        while (samples_.size() > kSamples) samples_.pop_front();
        return Json{ { "ms", ms } };
    }

    Json StateJson(ipt::ModuleContext& ctx) {
        std::vector<double> sorted(samples_.begin(), samples_.end());
        std::sort(sorted.begin(), sorted.end());
        Json samples = Json::array();
        for (double s : samples_) samples.push_back(static_cast<int>(s));
        return Json{ { "open", ctx.Platform().OwnWindowOpen(kTitle) },
                     { "visible", ctx.Platform().OwnWindowVisible(kTitle) },
                     { "natives", natives_.size() },
                     { "runs", runs_ },
                     { "lastRun", lastRun_ },
                     { "recents", Recents(ctx) },
                     { "showMs", samples },
                     { "medianShowMs", sorted.empty() ? Json(nullptr) : Json(static_cast<int>(sorted[sorted.size() / 2])) } };
    }

    AIMenuSuite* menu_ = nullptr;
    AICommandManagerSuite* command_ = nullptr;
    std::vector<cp::NativeEntry> natives_;
    std::map<std::string, AICommandID> ids_;
    std::map<std::string, std::string> labels_;

    bool pendingShow_ = false;
    double showAt_ = 0;
    std::deque<double> samples_;
    Json failure_ = nullptr;
    Json lastRun_ = nullptr;
    int runs_ = 0;
};

} // namespace

IPT_REGISTER_MODULE(CommandPaletteModule, "command-palette")
