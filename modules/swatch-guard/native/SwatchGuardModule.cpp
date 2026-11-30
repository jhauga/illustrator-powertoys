// Swatch Guard: swatches a CC Library item or a swatch library added as a
// side effect are moved into a swatch group of their own (or removed), and
// nothing the person added on purpose is touched. The rules are in
// logic/Guard; this side reads the swatch list, keeps the signals around
// each change, and carries out cleanups.
//
// From the spikes: the swatch list notifier only notes the change and its
// time, and the list is read in a debounced task (never inside a
// notifier); the last pointer-down and its window come from the core's
// input hook (S1); the baseline is kept per document (S4); a cleanup is a
// deferred edit joined to the person's step, so one Undo takes back both
// the library apply and the cleanup (S6). A swatch library's panel looks
// like every other native panel (S1), so the swatch libraries open in
// panels are read for the new swatches' names after a native panel's click.

#include <ipt/Module.h>
#include <ipt/ModuleContext.h>

#include "logic/Guard.h"

#include "AIColor.h"
#include "AICustomColor.h"
#include "AIGradient.h"
#include "AIMatchingArt.h"
#include "AIPathStyle.h"
#include "AIPattern.h"
#include "AISwatchLibraries.h"
#include "AISwatchList.h"
#include "IAIUnicodeString.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

namespace sg = ipt::swatch_guard;
using ipt::Json;

constexpr const char* kId = "swatch-guard";
constexpr const char* kLabel = "PowerToys: Swatch Guard";
constexpr const char* kSubmenu = "Swatch Guard";
constexpr int kDiffMs = 60;
constexpr std::size_t kHistoryMax = 20;
constexpr std::size_t kDecisionsMax = 40;

constexpr const char* kSwatchListChangedInternally = "AI Swatch List Changed Internally Notifier";

// Commands that bring swatches in on purpose. One that runs after a panel
// click means the next new swatch is its doing, not the panel's (the list
// S4's probe watched).
constexpr const char* kCommands[] = {
    "AI Command Notifier: After Paste",
    "AI Command Notifier: After Paste in Front",
    "AI Command Notifier: After Paste in Back",
    "AI Command Notifier: After Paste in Place",
    "AI Command Notifier: After AI Place",
    "AI Command Notifier: After Define Pattern Menu Item",
    "AI Command Notifier: After Recolor Art Dialog",
    "AI Command Notifier: After Adobe Harmony Palette",
    "AI Command Notifier: After Adobe Swatches Menu Item",
};

// One clock for clicks, commands and changes. Clicks are stamped when the
// handler sees them, so the hook's own clock does not matter.
double Now() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

std::string LocalTime() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char text[32];
    std::strftime(text, sizeof text, "%Y-%m-%d %H:%M:%S", &tm);
    return text;
}

template <typename T>
T* Acquire(ipt::ModuleContext& ctx, const char* name, int version) {
    return static_cast<T*>(const_cast<void*>(ctx.Host().Suite(name, version)));
}

struct DocState {
    bool baselined = false;
    std::set<std::string> known;
};

// A swatch as read, with what the SDK calls need.
struct Entry {
    AISwatchRef ref = nullptr;
    sg::Swatch swatch;
    AIColor color{};
};

// What brings a removed swatch back.
struct Restore {
    sg::Swatch swatch;
    AIColor color{};
    AICustomColor custom{};
    std::string customName;
    ai::int16 gradientType = 0;
    std::vector<AIGradientStop> stops;
};

struct Wanted {
    sg::Swatch swatch;
    sg::Step step = sg::Step::Keep;
};

// A swatch library open in a panel (Window > Swatch Libraries, or Other
// Library).
struct OpenLibrary {
    std::string name;
    AISwatchListRef list = nullptr;
};

class SwatchGuardModule final : public ipt::IModule {
public:
    void Register(ipt::ModuleContext& ctx) override {
        list_ = Acquire<AISwatchListSuite>(ctx, kAISwatchListSuite, kAISwatchListSuiteVersion);
        group_ = Acquire<AISwatchGroupSuite>(ctx, kAISwatchGroupSuite, kAISwatchGroupSuiteVersion);
        custom_ = Acquire<AICustomColorSuite>(ctx, kAICustomColorSuite, kAICustomColorSuiteVersion);
        gradient_ = Acquire<AIGradientSuite>(ctx, kAIGradientSuite, kAIGradientSuiteVersion);
        pattern_ = Acquire<AIPatternSuite>(ctx, kAIPatternSuite, kAIPatternSuiteVersion);
        style_ = Acquire<AIPathStyleSuite>(ctx, kAIPathStyleSuite, kAIPathStyleSuiteVersion);
        match_ = Acquire<AIMatchingArtSuite>(ctx, kAIMatchingArtSuite, kAIMatchingArtSuiteVersion);
        // The swatch libraries suite comes from a plug-in of Illustrator's
        // own, so it is asked for when needed (OpenLibraries), not here.

        for (const char* name : { ipt::notifiers::SwatchListChanged, kSwatchListChangedInternally }) {
            ctx.Notifiers().Subscribe(name, [this, &ctx](const ipt::Notice& n) { OnSwatchNotice(ctx, n); });
        }
        for (const char* name : { ipt::notifiers::DocumentOpened, ipt::notifiers::DocumentNew, ipt::notifiers::DocumentChanged }) {
            ctx.Notifiers().Subscribe(name, [this, &ctx](const ipt::Notice&) { ScheduleDiff(ctx); });
        }
        for (const char* name : kCommands) {
            ctx.Notifiers().Subscribe(name, [this](const ipt::Notice&) { commandAt_ = Now(); });
        }
        // In the hook: no SDK call, no allocation. A click in PowerToys' own
        // HTML panel (the Custom Layers Panel) comes twice: from the hook as
        // an HTML panel's, then from the panel as ours, which wins.
        ctx.Input().OnPointerDown([this](const ipt::PointerEvent& e) {
            pointerAt_ = Now();
            pointerWindow_ = e.ours ? ipt::WindowKind::Other : e.window;
            hasPointer_ = true;
        });

        const auto docOpen = [&ctx](ipt::MenuState& s) { s.enabled = ctx.Docs().HasActive(); };
        ctx.Menus().Add({ .id = "swatch-guard.clean-now",
                          .anchor = ipt::MenuAnchor::PowerToysSubmenu,
                          .label = "Clean Now…",
                          .submenu = kSubmenu,
                          .run = [this, &ctx] {
                              // The page shows its Clean Now list in view.
                              reviewAsked_ = true;
                              ctx.Bridge().OpenSettings(kId);
                              ctx.Bridge().Emit("swatch-guard.review", Json::object());
                          },
                          .update = docOpen });
        ctx.Menus().Add({ .id = "swatch-guard.undo-last",
                          .anchor = ipt::MenuAnchor::PowerToysSubmenu,
                          .label = "Undo Last Cleanup",
                          .submenu = kSubmenu,
                          .run = [this, &ctx] { UndoLastCleanup(ctx); },
                          .update = [this, &ctx](ipt::MenuState& s) { s.enabled = LastCleanupIndex(ctx) >= 0; } });
        ctx.Menus().Add({ .id = "swatch-guard.trust",
                          .anchor = ipt::MenuAnchor::PowerToysSubmenu,
                          .label = "Trust Current Swatches",
                          .submenu = kSubmenu,
                          .run = [this, &ctx] { Trust(ctx); },
                          .update = docOpen });

        auto& bridge = ctx.Bridge();
        bridge.Handle("swatch-guard.history", [&ctx](const Json&) { return Json{ { "entries", History(ctx) } }; });
        bridge.Handle("swatch-guard.candidates", [this, &ctx](const Json&) { return CandidatesJson(ctx); });
        bridge.Handle("swatch-guard.clean", [this, &ctx](const Json& p) { return CleanNow(ctx, p.at("names")); },
                      Json{ { "names", "array" } });
        bridge.Handle("swatch-guard.undoLastCleanup", [this, &ctx](const Json&) { return UndoLastCleanup(ctx); });
        bridge.Handle("swatch-guard.trust", [this, &ctx](const Json&) { return Trust(ctx); });
        bridge.Handle("swatch-guard.state", [this, &ctx](const Json&) { return StateJson(ctx); });
    }

    void Enable(ipt::ModuleContext& ctx) override {
        if (!list_ || !group_) {
            ctx.Status().Error("Illustrator did not hand over the swatch suites this module needs.");
            return;
        }
        hookShown_ = -1;
        ctx.Tasks().Defer([this, &ctx] { ShowHookStatus(ctx); }); // the hook goes on once this returns
        // And follows Let modules watch the mouse wheel and clicks after that.
        ctx.Tasks().Every(1000, [this, &ctx] { ShowHookStatus(ctx); });
        changeAt_ = -1;
        ScheduleDiff(ctx); // the front document's swatches become its baseline
    }

    void Disable(ipt::ModuleContext&) override {
        changeAt_ = -1;
        resync_ = false;
    }

private:
    sg::Options OptionsFor(ipt::ModuleContext& ctx) const { return sg::OptionsFrom(ctx.Settings().Values()); }

    // Without the input hook no click is seen, so nothing is cleaned up on
    // its own; the settings page says so. Looked at again every second and
    // with every diff.
    void ShowHookStatus(ipt::ModuleContext& ctx) {
        const int on = ctx.Input().Active() ? 1 : 0;
        if (on == hookShown_) return;
        hookShown_ = on;
        if (on) ctx.Status().Ok();
        else ctx.Status().Warning("General > Advanced > Let modules watch the mouse wheel and clicks is off, so no swatch can "
                                  "be told to come from a library: nothing is cleaned up on its own. Clean Now still works.");
    }

    // --- Notices: noted here, read later ----------------------------------

    // Our own cleanups are not skipped as echoes: what a cleanup moves,
    // removes or brings back is known before its notices come, so they
    // find nothing new. (An edit run inside a script call marks the rest of
    // that call as ours too, which would hide a change the script makes
    // after it.)
    void OnSwatchNotice(ipt::ModuleContext& ctx, const ipt::Notice& n) {
        ++stats_.notices;
        if (n.duringUndo) resync_ = true; // the person's Undo or Redo: take the list as it is
        else changeAt_ = Now();           // the latest notice: a click after an earlier change still counts
        ScheduleDiff(ctx);
    }

    void ScheduleDiff(ipt::ModuleContext& ctx) {
        ctx.Tasks().Debounce("diff", kDiffMs, [this, &ctx] { Diff(ctx); });
    }

    // --- Reading ------------------------------------------------------------

    std::string Describe(const AIColor& color, bool* spot, bool* registration) const {
        char text[160];
        switch (color.kind) {
        case kGrayColor:
            std::snprintf(text, sizeof text, "gray %.4f", color.c.g.gray);
            return text;
        case kFourColor:
            std::snprintf(text, sizeof text, "cmyk %.4f %.4f %.4f %.4f", color.c.f.cyan, color.c.f.magenta, color.c.f.yellow,
                          color.c.f.black);
            return text;
        case kThreeColor:
            std::snprintf(text, sizeof text, "rgb %.4f %.4f %.4f", color.c.rgb.red, color.c.rgb.green, color.c.rgb.blue);
            return text;
        case kCustomColor: {
            ai::UnicodeString name;
            if (custom_ && color.c.c.color) {
                custom_->GetCustomColorName(color.c.c.color, name);
                AICustomColor def{};
                if (custom_->GetCustomColor(color.c.c.color, &def) == kNoErr) {
                    if (spot) *spot = (def.flag & kCustomSpotColor) != 0;
                    if (registration) *registration = (def.flag & kCustomRegistrationColor) != 0;
                }
            }
            return "custom \"" + name.as_UTF8() + "\"";
        }
        case kGradient: {
            ai::UnicodeString name;
            if (gradient_ && color.c.b.gradient) gradient_->GetGradientName(color.c.b.gradient, name);
            return "gradient \"" + name.as_UTF8() + "\"";
        }
        case kPattern: {
            ai::UnicodeString name;
            if (pattern_ && color.c.p.pattern) pattern_->GetPatternName(color.c.p.pattern, name);
            return "pattern \"" + name.as_UTF8() + "\"";
        }
        default: return "none";
        }
    }

    static const char* KindWord(const AIColor& color) {
        switch (color.kind) {
        case kGrayColor: return "gray";
        case kFourColor: return "cmyk";
        case kThreeColor: return "rgb";
        case kCustomColor: return "custom";
        case kGradient: return "gradient";
        case kPattern: return "pattern";
        default: return "none";
        }
    }

    AISwatchListRef List() const {
        AISwatchListRef list = nullptr;
        if (!list_ || list_->GetSwatchList(nullptr, &list) != kNoErr) return nullptr;
        return list;
    }

    std::vector<Entry> Read() const {
        std::vector<Entry> out;
        AISwatchListRef list = List();
        if (!list) return out;
        std::map<AISwatchRef, std::string> groups;
        if (group_) {
            const ai::int32 count = group_->CountSwatchGroups(list);
            for (ai::int32 g = 1; g < count; ++g) { // 0 is the general group
                AISwatchGroupRef group = group_->GetNthSwatchGroup(list, g);
                if (!group) continue;
                ai::UnicodeString name;
                group_->GetSwatchGroupName(group, name);
                const ai::int32 n = group_->CountSwatches(group);
                for (ai::int32 i = 0; i < n; ++i) groups[group_->GetNthSwatch(group, i)] = name.as_UTF8();
            }
        }
        const ai::int32 count = list_->CountSwatches(list);
        out.reserve(static_cast<std::size_t>(std::max<ai::int32>(count, 0)));
        for (ai::int32 i = 0; i < count; ++i) {
            AISwatchRef ref = list_->GetNthSwatch(list, i);
            if (!ref) continue;
            Entry e = ReadEntry(ref);
            if (const auto it = groups.find(e.ref); it != groups.end()) e.swatch.group = it->second;
            out.push_back(std::move(e));
        }
        return out;
    }

    // A swatch's name, kind and definition, from any swatch list; the group
    // is the caller's to add.
    Entry ReadEntry(AISwatchRef ref) const {
        Entry e;
        e.ref = ref;
        ai::UnicodeString name;
        list_->GetSwatchName(ref, name);
        e.swatch.name = name.as_UTF8();
        bool spot = false, registration = false;
        if (list_->GetAIColor(ref, &e.color) == kNoErr) {
            e.swatch.definition = Describe(e.color, &spot, &registration);
            e.swatch.kind = registration ? sg::Kind::Other : sg::KindFrom(KindWord(e.color), spot);
        }
        return e;
    }

    // The swatch libraries open in panels now. Null when Illustrator does not
    // hand over its swatch libraries, which the log says once: swatches a
    // swatch library adds are then kept.
    std::optional<std::vector<OpenLibrary>> OpenLibraries(ipt::ModuleContext& ctx) {
        auto* libraries = Acquire<AISwatchLibrariesSuite>(ctx, kAISwatchLibrariesSuite, kAISwatchLibrariesSuiteVersion);
        ai::int32 count = 0;
        if (!list_ || !libraries || libraries->CountLibraries(&count) != kNoErr) {
            if (!librariesMissing_) {
                ctx.Log().Warn("Illustrator did not hand over its swatch libraries: swatches a swatch library adds are kept");
            }
            librariesMissing_ = true;
            return std::nullopt;
        }
        std::vector<OpenLibrary> out;
        const AISwatchListRef document = List();
        // The count takes in the front document's own list, at 0; the
        // libraries Illustrator knows of follow, most of them never opened.
        for (ai::int32 n = 1; n < count; ++n) {
            if (!libraries->NthLibraryIsOpen(n, true)) continue; // shown in a panel now
            OpenLibrary l;
            if (libraries->GetNthLibrary(n, &l.list) != kNoErr || !l.list || l.list == document) continue;
            ai::UnicodeString name;
            libraries->GetNthLibraryName(n, name);
            l.name = name.as_UTF8();
            out.push_back(std::move(l));
        }
        return out;
    }

    // Which of these new swatches a swatch library open in a panel holds, by
    // sg::LibraryKey. Only swatches with one of their names are read.
    std::set<std::string> HeldByOpenLibraries(ipt::ModuleContext& ctx, const std::vector<sg::Swatch>& fresh) {
        std::set<std::string> held;
        const auto open = OpenLibraries(ctx);
        if (!open) return held;
        std::set<std::string> names;
        for (const sg::Swatch& s : fresh) names.insert(s.name);
        for (const OpenLibrary& l : *open) {
            const ai::int32 count = list_->CountSwatches(l.list);
            for (ai::int32 i = 0; i < count; ++i) {
                AISwatchRef ref = list_->GetNthSwatch(l.list, i);
                ai::UnicodeString name;
                if (!ref || list_->GetSwatchName(ref, name) != kNoErr || !names.count(name.as_UTF8())) continue;
                held.insert(sg::LibraryKey(ReadEntry(ref).swatch));
            }
        }
        return held;
    }

    sg::Paint Selection() const {
        sg::Paint paint;
        paint.selected = match_ && match_->IsSomeArtSelected();
        if (!style_) return paint;
        AIPathStyle style{};
        AIPathStyleMap map{};
        AIBoolean advanced = false;
        if (style_->GetCurrentPathStyle(&style, &map, nullptr, &advanced) != kNoErr) return paint;
        if (style.fillPaint) paint.fill = Describe(style.fill.color, nullptr, nullptr);
        if (style.strokePaint) paint.stroke = Describe(style.stroke.color, nullptr, nullptr);
        return paint;
    }

    // --- Deciding ------------------------------------------------------------

    void Diff(ipt::ModuleContext& ctx) {
        ShowHookStatus(ctx);
        const ipt::DocId id = ctx.Docs().Active();
        if (id == ipt::kNoDocument) {
            changeAt_ = -1;
            return;
        }
        DocState& st = ctx.Docs().State<DocState>(id);
        const double readAt = Now();
        const std::vector<Entry> entries = Read();
        if (!st.baselined || resync_) {
            // Opened, new, brought forward for the first time, switched on, or
            // the person's Undo: what is there now is known.
            for (const Entry& e : entries) st.known.insert(sg::Identity(e.swatch));
            st.baselined = true;
            resync_ = false;
            changeAt_ = -1;
            return;
        }
        if (changeAt_ < 0) return;
        const double changeAt = changeAt_;
        changeAt_ = -1;
        ++stats_.diffs;

        std::vector<sg::Swatch> now;
        now.reserve(entries.size());
        for (const Entry& e : entries) now.push_back(e.swatch);
        const std::vector<sg::Swatch> fresh = sg::NewSwatches(now, st.known);
        // Timed for its budget: under 20 ms with 2,000 swatches.
        stats_.lastDiffMs = (Now() - readAt) * 1000.0;
        stats_.maxDiffMs = std::max(stats_.maxDiffMs, stats_.lastDiffMs);
        stats_.lastSwatches = static_cast<int>(entries.size());
        if (fresh.empty()) return;

        sg::Signals signals;
        signals.hasPointer = hasPointer_;
        signals.pointerAt = pointerAt_;
        signals.pointerWindow = pointerWindow_;
        signals.lastCommandAt = commandAt_;
        const sg::Options o = OptionsFor(ctx);
        // Read only when they can matter: after a native panel's click in time.
        if (const double ago = changeAt - pointerAt_;
            hasPointer_ && pointerWindow_ == ipt::WindowKind::Panel && ago >= 0 && ago * 1000.0 <= o.originWindowMs) {
            signals.openLibrarySwatches = HeldByOpenLibraries(ctx, fresh);
        }
        const sg::Paint paint = Selection();

        std::vector<Wanted> act;
        for (const sg::Swatch& s : fresh) {
            st.known.insert(sg::Identity(s));
            const sg::Decision d = sg::Classify(s, signals, changeAt, paint, o);
            const sg::Step step = sg::StepFor(s, d, o);
            Note(s, d, step, signals, changeAt);
            if (d.library) ++stats_.library;
            else ++stats_.kept;
            if (step != sg::Step::Keep) act.push_back({ s, step });
            else if (d.library) ctx.Log().Info("kept \"" + s.name + "\" from a library: " + sg::KindName(s.kind) + " swatches are not guarded");
            else ctx.Log().Debug("kept new swatch \"" + s.name + "\" (" + sg::ReasonName(d.reason) + ")");
        }
        if (act.empty()) return;
        // Joined to the step that added them: one Undo takes back both.
        ctx.Edits().Defer(kLabel, [this, &ctx, id, act, o] {
            if (ctx.Docs().Active() != id) return; // another document came forward
            Act(ctx, act, o, true);
        }, ipt::UndoMode::MergeWithUser);
    }

    void Note(const sg::Swatch& s, const sg::Decision& d, sg::Step step, const sg::Signals& signals, double changeAt) {
        Json record{ { "name", s.name }, { "kind", sg::KindName(s.kind) }, { "group", s.group },
                     { "reason", sg::ReasonName(d.reason) }, { "step", sg::StepName(step) } };
        if (signals.hasPointer) {
            record["click"] = { { "window", ipt::WindowKindName(signals.pointerWindow) },
                                { "agoMs", static_cast<int>((changeAt - signals.pointerAt) * 1000.0) } };
        }
        decisions_.push_front(std::move(record));
        while (decisions_.size() > kDecisionsMax) decisions_.pop_back();
    }

    // --- Acting ---------------------------------------------------------------

    AISwatchGroupRef QuarantineGroup(AISwatchListRef list, const std::string& name) const {
        AISwatchGroupRef group = group_->GetSwatchGroupByName(list, ai::UnicodeString::FromUTF8(name));
        if (group) return group;
        if (group_->NewSwatchGroup(list, kAISGKindGeneric, -1, &group) != kNoErr || !group) return nullptr;
        group_->SetSwatchGroupName(group, ai::UnicodeString::FromUTF8(name));
        return group;
    }

    bool MoveTo(AISwatchListRef list, AISwatchRef swatch, AISwatchGroupRef to) const {
        AISwatchGroupRef from = nullptr;
        ai::int32 groupIndex = 0, swatchIndex = 0;
        if (group_->LocateSwatch(list, swatch, &from, &groupIndex, &swatchIndex) != kNoErr || !from) return false;
        if (from == to) return true;
        return group_->ReorderSwatchBetweenGroups(from, swatchIndex, to, -1) == kNoErr;
    }

    Restore Capture(const Entry& e) const {
        Restore r;
        r.swatch = e.swatch;
        r.color = e.color;
        if (e.color.kind == kCustomColor && custom_ && e.color.c.c.color) {
            custom_->GetCustomColor(e.color.c.c.color, &r.custom);
            ai::UnicodeString name;
            custom_->GetCustomColorName(e.color.c.c.color, name);
            r.customName = name.as_UTF8();
        }
        if (e.color.kind == kGradient && gradient_ && e.color.c.b.gradient) {
            const AIGradientHandle g = e.color.c.b.gradient;
            gradient_->GetGradientType(g, &r.gradientType);
            ai::int16 count = 0;
            gradient_->GetGradientStopCount(g, &count);
            for (ai::int16 i = 0; i < count; ++i) {
                AIGradientStop stop{};
                if (gradient_->GetNthGradientStop(g, i, &stop) == kNoErr) r.stops.push_back(stop);
            }
        }
        return r;
    }

    // In an edit of the caller's. Returns the history entry, or null when
    // nothing was done.
    Json Act(ipt::ModuleContext& ctx, const std::vector<Wanted>& wanted, const sg::Options& o, bool automatic) {
        AISwatchListRef list = List();
        if (!list || !group_) return nullptr;
        const std::vector<Entry> entries = Read();
        const std::string id = "c" + std::to_string(++cleanups_) + "-" + std::to_string(static_cast<long long>(std::time(nullptr)));
        Json done = Json::array();
        std::vector<Restore> restores;
        AISwatchGroupRef quarantine = nullptr;
        // Two swatches can be alike in every way (a script can make them):
        // each is acted on once.
        std::set<AISwatchRef> handled;
        for (const Wanted& w : wanted) {
            const auto it = std::find_if(entries.begin(), entries.end(), [&](const Entry& e) {
                return !handled.count(e.ref) && sg::Identity(e.swatch) == sg::Identity(w.swatch);
            });
            if (it == entries.end()) continue; // gone already
            handled.insert(it->ref);
            if (w.step == sg::Step::Quarantine) {
                if (!quarantine) quarantine = QuarantineGroup(list, o.quarantineGroup);
                if (!quarantine || !MoveTo(list, it->ref, quarantine)) {
                    ctx.Log().Warn("could not move \"" + w.swatch.name + "\" into the group " + o.quarantineGroup);
                    continue;
                }
            } else if (w.step == sg::Step::Remove) {
                Restore r = Capture(*it);
                // The custom color stays defined, so art painted with it
                // stays linked; a pattern in use stays defined (S4).
                if (list_->RemoveSwatch(list, it->ref, false) != kNoErr) {
                    ctx.Log().Warn("could not remove \"" + w.swatch.name + "\"");
                    continue;
                }
                restores.push_back(std::move(r));
            } else {
                continue;
            }
            done.push_back({ { "name", w.swatch.name }, { "kind", sg::KindName(w.swatch.kind) }, { "group", it->swatch.group } });
        }
        if (done.empty()) return nullptr;
        const bool quarantined = wanted.front().step == sg::Step::Quarantine;
        Json entry{ { "id", id },
                    { "document", ctx.Docs().ActiveName() },
                    { "time", LocalTime() },
                    { "action", quarantined ? "quarantine" : "remove" },
                    { "group", quarantined ? o.quarantineGroup : "" },
                    { "automatic", automatic },
                    { "undone", false },
                    { "swatches", done } };
        Json history = History(ctx);
        history.insert(history.begin(), entry);
        while (history.size() > kHistoryMax) history.erase(history.end() - 1);
        ctx.State().Write("history", history);
        if (!restores.empty()) restores_[id] = std::move(restores);
        sessionCleanups_[ctx.Docs().Active()].push_back(id);
        stats_.cleaned += static_cast<int>(done.size());
        ctx.Log().Info(std::string(quarantined ? "moved " : "removed ") + std::to_string(done.size()) + " swatch(es)" +
                       (quarantined ? " into " + o.quarantineGroup : "") + (automatic ? " that a library item added" : " (Clean Now)"));
        ctx.Bridge().Emit("swatch-guard.changed", Json{ { "document", entry["document"] } });
        return entry;
    }

    static Json History(ipt::ModuleContext& ctx) {
        Json h = ctx.State().Read("history");
        return h.is_array() ? h : Json::array();
    }

    // The newest cleanup made in the front document this session that is
    // not undone yet. Older ones stay in the history to read: a name such
    // as Untitled-1 comes back in every session.
    int LastCleanupIndex(ipt::ModuleContext& ctx) const {
        if (!ctx.Docs().HasActive()) return -1;
        const auto mine = sessionCleanups_.find(ctx.Docs().Active());
        if (mine == sessionCleanups_.end()) return -1;
        const Json h = History(ctx);
        for (std::size_t i = 0; i < h.size(); ++i) {
            const std::string id = h[i].value("id", "");
            if (!h[i].value("undone", false) && std::find(mine->second.begin(), mine->second.end(), id) != mine->second.end()) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    // --- Menus and bridge -------------------------------------------------------

    Json CandidatesJson(ipt::ModuleContext& ctx) {
        const sg::Options o = OptionsFor(ctx);
        Json list = Json::array();
        if (ctx.Docs().HasActive()) {
            std::vector<sg::Swatch> all;
            for (const Entry& e : Read()) all.push_back(e.swatch);
            for (const sg::Swatch& s : sg::Candidates(all, o)) {
                list.push_back({ { "name", s.name }, { "kind", sg::KindName(s.kind) }, { "group", s.group } });
            }
        }
        // Once after Clean Now…, for a page that opened with the window and
        // so missed swatch-guard.review.
        const bool review = reviewAsked_;
        reviewAsked_ = false;
        return Json{ { "document", ctx.Docs().HasActive() ? ctx.Docs().ActiveName() : "" },
                     { "action", o.action == sg::Action::Remove ? "remove" : "quarantine" },
                     { "group", o.quarantineGroup },
                     { "swatches", list },
                     { "review", review } };
    }

    // The swatches the person confirmed in the settings window, by name.
    Json CleanNow(ipt::ModuleContext& ctx, const Json& names) {
        if (!ctx.Docs().HasActive()) throw ipt::MethodError("unavailable", "No document is open.");
        std::set<std::string> asked;
        for (const auto& n : names) {
            if (n.is_string()) asked.insert(n.get<std::string>());
        }
        const sg::Options o = OptionsFor(ctx);
        const sg::Step step = o.action == sg::Action::Remove ? sg::Step::Remove : sg::Step::Quarantine;
        std::vector<Wanted> wanted;
        const ipt::DocId id = ctx.Docs().Active();
        for (const Entry& e : Read()) {
            if (asked.count(e.swatch.name) && e.swatch.kind != sg::Kind::Other) wanted.push_back({ e.swatch, step });
        }
        Json entry = nullptr;
        if (!wanted.empty()) {
            ctx.Edits().Run(std::string(kLabel) + " Clean Up", [&] { entry = Act(ctx, wanted, o, false); });
            // What is left is known, so it is not decided again.
            DocState& st = ctx.Docs().State<DocState>(id);
            for (const Entry& e : Read()) st.known.insert(sg::Identity(e.swatch));
            st.baselined = true;
        }
        return Json{ { "cleaned", entry.is_null() ? 0 : entry["swatches"].size() }, { "entry", entry } };
    }

    bool RestoreOne(AISwatchListRef list, const Restore& r) const {
        AIColor color = r.color;
        if (color.kind == kCustomColor) {
            if (!custom_) return false;
            if (!color.c.c.color || !custom_->ValidateCustomColor(color.c.c.color)) {
                AICustomColor def = r.custom;
                AICustomColorHandle handle = nullptr;
                if (custom_->NewCustomColor(&def, ai::UnicodeString::FromUTF8(r.customName), &handle) != kNoErr) return false;
                color.c.c.color = handle;
            }
        } else if (color.kind == kGradient) {
            if (!gradient_) return false;
            if (!color.c.b.gradient || !gradient_->ValidateGradient(color.c.b.gradient)) {
                // Removing a gradient's swatch removes its definition (S4):
                // made again from its stops.
                AIGradientHandle g = nullptr;
                if (gradient_->NewGradient(&g) != kNoErr || !g) return false;
                std::string name = r.swatch.definition;
                if (name.rfind("gradient \"", 0) == 0 && name.size() > 11) name = name.substr(10, name.size() - 11);
                gradient_->SetGradientName(g, ai::UnicodeString::FromUTF8(name));
                gradient_->SetGradientType(g, r.gradientType);
                ai::int16 have = 0;
                gradient_->GetGradientStopCount(g, &have);
                for (std::size_t i = 0; i < r.stops.size(); ++i) {
                    AIGradientStop stop = r.stops[i];
                    const auto n = static_cast<ai::int16>(i);
                    if (n < have) gradient_->SetNthGradientStop(g, n, &stop);
                    else gradient_->InsertGradientStop(g, n, &stop);
                }
                for (ai::int16 extra = have - 1; extra >= static_cast<ai::int16>(r.stops.size()); --extra) {
                    AIGradientStop gone{};
                    gradient_->DeleteGradientStop(g, extra, &gone);
                }
                color.c.b.gradient = g;
            }
        } else if (color.kind == kPattern) {
            // A pattern no art used went with its swatch; it cannot be made again.
            if (!pattern_ || !color.c.p.pattern || !pattern_->ValidatePattern(color.c.p.pattern)) return false;
        }
        AISwatchRef swatch = list_->InsertNthSwatch(list, -1);
        if (!swatch) return false;
        list_->SetSwatchName(swatch, ai::UnicodeString::FromUTF8(r.swatch.name));
        if (list_->SetAIColor(swatch, &color) != kNoErr) return false;
        if (!r.swatch.group.empty()) {
            if (AISwatchGroupRef home = group_->GetSwatchGroupByName(list, ai::UnicodeString::FromUTF8(r.swatch.group))) {
                MoveTo(list, swatch, home);
            }
        }
        return true;
    }

    Json UndoLastCleanup(ipt::ModuleContext& ctx) {
        const int index = LastCleanupIndex(ctx);
        if (index < 0) throw ipt::MethodError("unavailable", "There is no cleanup of this document to undo.");
        Json history = History(ctx);
        Json& entry = history[static_cast<std::size_t>(index)];
        int restored = 0;
        Json failed = Json::array();
        ctx.Edits().Run(std::string(kLabel) + " Undo Cleanup", [&] {
            AISwatchListRef list = List();
            if (!list || !group_) return;
            if (entry.value("action", "") == "quarantine") {
                AISwatchGroupRef from = group_->GetSwatchGroupByName(list, ai::UnicodeString::FromUTF8(entry.value("group", "")));
                AISwatchGroupRef general = group_->GetNthSwatchGroup(list, 0);
                for (const Json& s : entry["swatches"]) {
                    const std::string name = s.value("name", "");
                    AISwatchRef swatch = from ? group_->GetSwatchByName(from, ai::UnicodeString::FromUTF8(name)) : nullptr;
                    AISwatchGroupRef home = general;
                    if (const std::string g = s.value("group", ""); !g.empty()) {
                        if (AISwatchGroupRef named = group_->GetSwatchGroupByName(list, ai::UnicodeString::FromUTF8(g))) home = named;
                    }
                    if (swatch && home && MoveTo(list, swatch, home)) ++restored;
                    else failed.push_back(name);
                }
                if (from && group_->CountSwatches(from) == 0) group_->RemoveSwatchGroup(list, from, false);
            } else {
                const auto it = restores_.find(entry.value("id", ""));
                for (const Json& s : entry["swatches"]) {
                    const std::string name = s.value("name", "");
                    bool ok = false;
                    if (it != restores_.end()) {
                        for (const Restore& r : it->second) {
                            if (r.swatch.name == name) ok = RestoreOne(list, r);
                        }
                    }
                    if (ok) ++restored;
                    else failed.push_back(name);
                }
            }
        }, ipt::UndoMode::Normal);
        entry["undone"] = true;
        ctx.State().Write("history", history);
        // Back as they were, and known as before.
        if (const ipt::DocId id = ctx.Docs().Active(); id != ipt::kNoDocument) {
            DocState& st = ctx.Docs().State<DocState>(id);
            for (const Entry& e : Read()) st.known.insert(sg::Identity(e.swatch));
        }
        if (!failed.empty()) ctx.Log().Warn("Undo Last Cleanup could not bring back " + std::to_string(failed.size()) + " swatch(es)");
        ctx.Bridge().Emit("swatch-guard.changed", Json{ { "document", entry["document"] } });
        return Json{ { "restored", restored }, { "failed", failed }, { "document", entry["document"] } };
    }

    Json Trust(ipt::ModuleContext& ctx) {
        if (!ctx.Docs().HasActive()) throw ipt::MethodError("unavailable", "No document is open.");
        DocState& st = ctx.Docs().State<DocState>(ctx.Docs().Active());
        st.known.clear();
        for (const Entry& e : Read()) st.known.insert(sg::Identity(e.swatch));
        st.baselined = true;
        changeAt_ = -1;
        return Json{ { "known", st.known.size() } };
    }

    // --- For tests and troubleshooting ----------------------------------------

    Json StateJson(ipt::ModuleContext& ctx) {
        Json decisions = Json::array();
        for (const Json& d : decisions_) decisions.push_back(d);
        Json out{ { "hook", ctx.Input().Active() },
                  { "pending", changeAt_ >= 0 },
                  { "stats", { { "notices", stats_.notices }, { "diffs", stats_.diffs }, { "library", stats_.library },
                               { "kept", stats_.kept }, { "cleaned", stats_.cleaned }, { "lastDiffMs", stats_.lastDiffMs },
                               { "maxDiffMs", stats_.maxDiffMs }, { "lastSwatches", stats_.lastSwatches } } },
                  { "decisions", decisions } };
        if (hasPointer_) out["lastClick"] = { { "window", ipt::WindowKindName(pointerWindow_) }, { "agoMs", static_cast<int>((Now() - pointerAt_) * 1000.0) } };
        if (ctx.Docs().HasActive()) {
            const DocState& st = ctx.Docs().State<DocState>(ctx.Docs().Active());
            out["document"] = ctx.Docs().ActiveName();
            out["baselined"] = st.baselined;
            out["known"] = st.known.size();
            // Null when Illustrator does not hand over its swatch libraries.
            if (const auto open = OpenLibraries(ctx)) {
                Json names = Json::array();
                for (const OpenLibrary& l : *open) names.push_back(l.name);
                out["openSwatchLibraries"] = std::move(names);
            } else {
                out["openSwatchLibraries"] = nullptr;
            }
        }
        return out;
    }

    AISwatchListSuite* list_ = nullptr;
    AISwatchGroupSuite* group_ = nullptr;
    AICustomColorSuite* custom_ = nullptr;
    AIGradientSuite* gradient_ = nullptr;
    AIPatternSuite* pattern_ = nullptr;
    AIPathStyleSuite* style_ = nullptr;
    AIMatchingArtSuite* match_ = nullptr;
    bool librariesMissing_ = false; // said in the log once

    bool hasPointer_ = false;
    double pointerAt_ = 0;
    ipt::WindowKind pointerWindow_ = ipt::WindowKind::Other;
    double commandAt_ = -1;
    double changeAt_ = -1; // the latest change not looked at yet
    bool resync_ = false;
    int hookShown_ = -1;
    bool reviewAsked_ = false; // Clean Now… was chosen; the page has not looked yet

    std::deque<Json> decisions_;
    std::map<std::string, std::vector<Restore>> restores_; // this session's removals, by history id
    std::map<ipt::DocId, std::vector<std::string>> sessionCleanups_; // this session's history ids, by document
    int cleanups_ = 0;
    struct {
        int notices = 0, diffs = 0, library = 0, kept = 0, cleaned = 0, lastSwatches = 0;
        double lastDiffMs = 0, maxDiffMs = 0;
    } stats_;
};

} // namespace

IPT_REGISTER_MODULE(SwatchGuardModule, "swatch-guard")
