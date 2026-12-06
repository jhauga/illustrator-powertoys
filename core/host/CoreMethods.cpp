// The core's bridge methods: core.* always, and test.* in builds made with
// IPT_TEST_HOOKS for the integration scenarios.

#include "host/Plugin.h"

#include "lib/Envelope.h"
#include "lib/Files.h"

#include "platform/Clipboard.h"
#include "platform/InputHook.h"
#include "platform/OwnWindows.h"
#include "platform/Paths.h"

#include <ipt/SdkInfo.h>
#include <ipt/Version.h>

#include "AIActionManager.h"
#include "AIArt.h"
#include "AIColorConversion.h"
#include "AICommandManager.h"
#include "AIContext.h"
#include "AICSXSExtension.h"
#include "AICustomColor.h"
#include "AIDictionary.h"
#include "AIDocumentView.h"
#include "AIFilePath.h"
#include "AIGradient.h"
#include "AIGroup.h"
#include "AIIsolationMode.h"
#include "AILayer.h"
#include "AIMatchingArt.h"
#include "AIMdMemory.h"
#include "AIPathStyle.h"
#include "AIPattern.h"
#include "AISwatchLibraries.h"
#include "AISwatchList.h"
#include "IAIUnicodeString.h"

#include <chrono>

namespace ipt::host {
namespace {

#ifdef _WIN32
constexpr const char* kPlatform = "windows";
#else
constexpr const char* kPlatform = "macos";
#endif

const char* ToString(StatusLevel level) {
    switch (level) {
    case StatusLevel::Ok: return "ok";
    case StatusLevel::Warning: return "warning";
    case StatusLevel::Error: return "error";
    }
    return "ok";
}

std::string RequireModuleId(const Json& params) { return params.at("module").get<std::string>(); }

} // namespace

Json Plugin::ModuleJson(const Registry::Record& r) const {
    return Json{ { "id", r.info.id },
                 { "name", r.info.name },
                 { "summary", r.info.summary },
                 { "stability", r.info.stability },
                 { "unofficial", r.info.unofficial },
                 { "defaultEnabled", r.info.defaultEnabled },
                 { "testedHosts", r.info.testedHosts },
                 { "docs", r.info.docs },
                 { "settingsVersion", r.info.settingsVersion },
                 { "schema", r.info.settings },
                 { "ui", r.info.ui },
                 { "enabled", settings_->Enabled(r.info.id) },
                 { "state", ToString(r.state) },
                 { "status", Json{ { "level", ToString(r.statusLevel) }, { "message", r.statusMessage } } } };
}

Json Plugin::SetEnabled(const std::string& id, bool enabled) {
    Registry::Record* record = registry_.Find(id);
    if (!record) throw MethodError("unknown", "There is no module \"" + id + "\".", "module");
    settings_->SetEnabled(id, enabled);
    SaveSettings();
    std::string reason;
    if (enabled) {
        registry_.ResetBudget(id); // switching on again is the "try again"
        reason = registry_.Enable(id, Gate()).reason;
    } else {
        registry_.Disable(id);
    }
    notifiers_.UpdateActive();
    return Json{ { "module", id }, { "enabled", enabled }, { "state", ToString(record->state) }, { "reason", reason } };
}

Json Plugin::ApplyPatch(const std::string& id, const Json& patch) {
    if (id == "core") {
        const PatchResult result = settings_->PatchCore(patch);
        if (!result.ok) {
            Json details = Json::array();
            for (const auto& e : result.errors) details.push_back({ { "path", e.path }, { "code", e.code }, { "message", e.message } });
            throw MethodError("invalid", result.errors.front().message, result.errors.front().path, details);
        }
        SaveSettings();
        ApplyCoreSettings();
        events_.Push("core.settingsChanged", Json{ { "module", "core" }, { "changed", result.changed } });
        return Json{ { "module", "core" }, { "values", result.after }, { "changed", result.changed } };
    }
    auto it = services_.find(id);
    if (it == services_.end()) throw MethodError("unknown", "There is no module \"" + id + "\".", "module");
    const PatchResult result = settings_->Patch(id, patch);
    if (!result.ok) {
        Json details = Json::array();
        for (const auto& e : result.errors) details.push_back({ { "path", e.path }, { "code", e.code }, { "message", e.message } });
        throw MethodError("invalid", result.errors.front().message, result.errors.front().path, details);
    }
    SaveSettings();
    ModuleServices& services = *it->second;
    const Settings previous = services.CurrentSettings();
    services.SetSettings(result.after);
    if (!result.changed.empty() && registry_.IsActive(id)) {
        registry_.Invoke(id, "settings", [&] {
            registry_.Find(id)->module->OnSettingsChanged(services.Context(), services.CurrentSettings(), previous);
        });
    }
    events_.Push("core.settingsChanged", Json{ { "module", id }, { "changed", result.changed } });
    return Json{ { "module", id }, { "values", result.after }, { "changed", result.changed } };
}

void Plugin::RegisterCoreMethods() {
    const auto add = [this](const char* method, Json shape, Bridge::Handler handler) {
        router_.Add("core", method, std::move(handler), std::move(shape));
    };

    add("core.hello", Json::object(), [this](const Json&) {
        return Json{ { "protocol", kProtocolVersion },
                     { "coreVersion", IPT_VERSION_STRING },
                     { "hostVersion", host_.ToString() },
                     { "sdkApiVersion", IPT_SDK_API_VERSION },
                     { "platform", kPlatform },
                     { "safeMode", safeMode_ != SafeModeReason::None },
                     { "safeModeReason", ToString(safeMode_) },
                     { "openPage", TakeOpenPage() },
                     { "limits", Json{ { "maxRequestBytes", kMaxRequestBytes } } },
                     // Methods the UI sends over the script transport.
                     { "bulk", router_.BulkMethods() } };
    });

    add("core.getInfo", Json::object(), [this](const Json&) {
#ifdef IPT_TEST_HOOKS
        const bool testHooks = true;
#else
        const bool testHooks = false;
#endif
        return Json{ { "version", IPT_VERSION_STRING },
                     { "hostVersion", host_.ToString() },
                     { "platform", kPlatform },
                     { "sdkApiVersion", IPT_SDK_API_VERSION },
                     { "safeMode", safeMode_ != SafeModeReason::None },
                     { "safeModeReason", ToString(safeMode_) },
                     { "testHooks", testHooks },
                     { "paths", Json{ { "settingsDir", paths_.settingsDir },
                                      { "settingsFile", paths_.SettingsFile() },
                                      { "stateFile", paths_.StateFile() },
                                      { "logsDir", paths_.logsDir },
                                      { "documentsDir", paths_.documentsDir },
                                      { "logFile", log_->CurrentFile() },
                                      { "snapshotsDir", paths_.DefaultSnapshotsDir() } } } };
    });

    add("core.listModules", Json::object(), [this](const Json&) {
        Json list = Json::array();
        for (Registry::Record* record : registry_.Records()) list.push_back(ModuleJson(*record));
        return Json{ { "modules", std::move(list) } };
    });

    add("core.getSettings", Json{ { "module", "string" } }, [this](const Json& params) {
        const std::string id = RequireModuleId(params);
        const SettingsSchema* schema = settings_->Schema(id);
        if (!schema) throw MethodError("unknown", "There is no module \"" + id + "\".", "module");
        const Json values = id == "core" ? settings_->Core() : settings_->Values(id);
        const Json raw = id == "core" ? CoreSchemaJson() : registry_.Find(id)->info.settings;
        return Json{ { "module", id }, { "values", values }, { "defaults", schema->Defaults() }, { "schema", raw } };
    });

    add("core.setSettings", Json{ { "module", "string" }, { "patch", "object" } },
        [this](const Json& params) { return ApplyPatch(RequireModuleId(params), params.at("patch")); });

    add("core.resetSettings", Json{ { "module", "string" } }, [this](const Json& params) {
        const std::string id = RequireModuleId(params);
        auto it = services_.find(id);
        if (it == services_.end()) throw MethodError("unknown", "There is no module \"" + id + "\".", "module");
        const Json defaults = settings_->Schema(id)->Defaults();
        Json patch = Json::object();
        for (const auto& [key, value] : defaults.items()) patch[key] = value;
        return ApplyPatch(id, patch);
    });

    add("core.setEnabled", Json{ { "module", "string" }, { "enabled", "boolean" } }, [this](const Json& params) {
        return SetEnabled(RequireModuleId(params), params.at("enabled").get<bool>());
    });

    add("core.leaveSafeMode", Json::object(), [this](const Json&) {
        const bool was = safeMode_ != SafeModeReason::None;
        safeMode_ = SafeModeReason::None;
        if (was) {
            const GateContext gate = Gate();
            for (Registry::Record* record : registry_.Records()) {
                if (settings_->Enabled(record->info.id)) registry_.Enable(record->info.id, gate);
            }
            notifiers_.UpdateActive();
            Log(LogLevel::Info, "core", "left safe mode");
        }
        return Json{ { "safeMode", false }, { "wasInSafeMode", was } };
    });

    add("core.confirmHost", Json{ { "module", "string" } }, [this](const Json& params) {
        const std::string id = RequireModuleId(params);
        if (!registry_.Find(id)) throw MethodError("unknown", "There is no module \"" + id + "\".", "module");
        Json confirmed = state_->Get("core", "confirmedHosts");
        if (!confirmed.is_object()) confirmed = Json::object();
        confirmed[id] = host_.major;
        StateSet("core", "confirmedHosts", confirmed);
        const Json result = settings_->Enabled(id) ? SetEnabled(id, true) : Json{ { "module", id } };
        return result;
    });

    add("core.openPath", Json{ { "kind", "string" } }, [this](const Json& params) {
        // An allowlist of kinds; a raw path from the UI is never opened.
        const std::string kind = params.at("kind").get<std::string>();
        std::string path;
        if (kind == "logs") path = paths_.logsDir;
        else if (kind == "settings") path = paths_.settingsDir;
        else if (kind == "snapshots") path = paths_.DefaultSnapshotsDir();
        else throw MethodError("invalid", "kind must be logs, settings or snapshots.", "kind");
        if (kind == "snapshots") files::CreateDirectories(path);
        return Json{ { "kind", kind }, { "opened", platform::OpenFolder(path) } };
    });

    add("core.log", Json{ { "level", "string" }, { "message", "string" }, { "source?", "string" } },
        [this](const Json& params) {
            const auto level = ParseLogLevel(params.at("level").get<std::string>());
            if (!level) throw MethodError("invalid", "level must be error, warn, info or debug.", "level");
            std::string source = params.value("source", std::string("ui"));
            if (source.size() > 40) source.resize(40);
            Log(*level, "ui", "[" + source + "] " + params.at("message").get<std::string>().substr(0, 2000));
            return Json{ { "logged", true } };
        });

    add("core.poll", Json{ { "after?", "integer" } }, [this](const Json& params) {
        const auto after = params.value("after", static_cast<std::int64_t>(0));
        return events_.Since(after < 0 ? 0 : static_cast<std::uint64_t>(after));
    });

    // A pointer-down in one of PowerToys' own HTML panels, which the input
    // hook sees only as an HTML panel's: handed to the modules' pointer
    // handlers marked as ours, after the hook's own (Swatch Guard then
    // knows it was not the Libraries panel).
    add("core.panelPointer", Json::object(), [this](const Json&) {
        PointerEvent e;
        e.window = WindowKind::CepPanel;
        e.ours = true;
        e.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        return Json{ { "delivered", inputs_.InjectPointer(e) } };
    });

    // The keyboard for one of PowerToys' HTML panels that lacks it: a docked
    // panel keeps none after a choice from its menu, so keys still reach
    // Illustrator. The page says where it is, in physical pixels.
    add("core.focusPage", Json{ { "left", "integer" }, { "top", "integer" }, { "width", "integer" }, { "height", "integer" } },
        [](const Json& params) {
            const auto at = [&](const char* key) { return static_cast<int>(params.at(key).get<std::int64_t>()); };
            return Json{ { "focused", platform::FocusPageAt(at("left"), at("top"), at("width"), at("height")) } };
        });

    add("core.openWindow", Json{ { "window", "string" }, { "page?", "string" } }, [this](const Json& params) {
        std::string error;
        bool queued = false;
        const std::string name = params.at("window").get<std::string>();
        // PowerToys Settings on a page: a module's id, or general.
        if (name == "settings" && params.contains("page")) {
            if (!OpenSettings(params.at("page").get<std::string>(), error)) {
                throw MethodError("unavailable", "The window did not open: " + error + ".", "page");
            }
            return Json{ { "window", name }, { "opened", true }, { "queued", false } };
        }
        if (!OpenWindow(name, error, &queued)) {
            throw MethodError("unavailable", "The window did not open: " + error + ".", "window");
        }
        return Json{ { "window", name }, { "opened", !queued }, { "queued", queued } };
    });

#ifdef IPT_SPIKES
    // Spike S3: round trips of a given size, and which thread served them.
    add("core.bench.echo", Json{ { "payload", "any" } }, [](const Json& params) {
        return Json{ { "payload", params.at("payload") } };
    });
#endif

    // Asks the host for every suite the plug-in uses, at this build's versions.
    add("core.suiteCheck", Json::object(), [this](const Json&) {
        struct Entry {
            const char* name;
            ai::int32 version;
        };
        static const Entry kSuites[] = {
            { kAIMenuSuite, kAIMenuSuiteVersion },
            { kAINotifierSuite, kAINotifierSuiteVersion },
            { kAITimerSuite, kAITimerSuiteVersion },
            { kAIAppContextSuite, kAIAppContextSuiteVersion },
            { kAILayerSuite, kAILayerSuiteVersion },
            { kAIArtSuite, kAIArtSuiteVersion },
            { kAIDictionarySuite, kAIDictionarySuiteVersion },
            { kAIMatchingArtSuite, kAIMatchingArtSuiteVersion },
            { kAIPathStyleSuite, kAIPathStyleSuiteVersion },
            { kAICustomColorSuite, kAICustomColorSuiteVersion },
            { kAISwatchListSuite, kAISwatchListSuiteVersion },
            { kAISwatchGroupSuite, kAISwatchGroupSuiteVersion },
            { kAIPatternSuite, kAIPatternSuiteVersion },
            { kAIGradientSuite, kAIGradientSuiteVersion },
            { kAIColorConversionSuite, kAIColorConversionSuiteVersion },
            { kAIDocumentSuite, kAIDocumentSuiteVersion },
            { kAIDocumentListSuite, kAIDocumentListSuiteVersion },
            { kAIUndoSuite, kAIUndoSuiteVersion },
            { kAIActionManagerSuite, kAIActionManagerSuiteVersion },
            { kAIDocumentViewSuite, kAIDocumentViewSuiteVersion },
            { kAICSXSExtensionSuite, kAICSXSExtensionSuiteVersion },
            { kAIRuntimeSuite, kAIRuntimeSuiteVersion },
            { kAIUnicodeStringSuite, kAIUnicodeStringSuiteVersion },
            // Taken by the modules since: Command Palette, the Custom Layers
            // Panel, Layers Bottom Cue, Color Copy, the core's paths, and
            // Swatch Guard's swatch libraries.
            { kAICommandManagerSuite, kAICommandManagerSuiteVersion },
            { kAIGroupSuite, kAIGroupSuiteVersion },
            { kAIIsolationModeSuite, kAIIsolationModeSuiteVersion },
            { kAIMdMemorySuite, kAIMdMemorySuiteVersion },
            { kAIFilePathSuite, kAIFilePathSuiteVersion },
            { kAISwatchLibrariesSuite, kAISwatchLibrariesSuiteVersion },
        };
        Json suites = Json::array();
        int failed = 0;
        for (const Entry& e : kSuites) {
            const bool ok = suites_.Get(e.name, e.version) != nullptr;
            if (!ok) ++failed;
            suites.push_back(Json{ { "name", e.name }, { "version", e.version }, { "ok", ok } });
        }
        return Json{ { "hostVersion", host_.ToString() }, { "sdkApiVersion", IPT_SDK_API_VERSION },
                     { "failed", failed }, { "suites", std::move(suites) } };
    });

#ifdef IPT_TEST_HOOKS
    router_.Add("test", "test.state", [this](const Json&) {
        Json modules = Json::object();
        for (Registry::Record* record : registry_.Records()) {
            modules[record->info.id] = Json{ { "state", ToString(record->state) },
                                             { "registered", record->registered },
                                             { "pendingTasks", tasks_.PendingFor(record->info.id) } };
        }
        return Json{ { "safeMode", safeMode_ != SafeModeReason::None },
                     { "safeModeReason", ToString(safeMode_) },
                     { "sentinelExists", files::Exists(paths_.SentinelFile()) },
                     { "sentinelWritten", sentinelWritten_ },
                     { "soon", Json{ { "ran", soon_.ran }, { "waited", soon_.waited } } },
                     { "startup", Json{ { "pluginMs", startup_.pluginMs }, { "startedMs", startup_.startedMs },
                                        { "cepReadyMs", startup_.cepReadyMs } } },
                     { "pendingTasks", tasks_.Pending() },
                     { "menuItems", menus_.Count() },
                     { "bridge", csxs_.StatsJson() },
                     { "edits", edits_.StatsJson() },
                     { "notifiers", notifiers_.Count() },
                     { "modules", std::move(modules) } };
    });
    router_.Add("test", "test.echo", [](const Json& params) {
        return Json{ { "payload", params.at("payload") } };
    }, Json{ { "payload", "any" } });
    router_.Add("test", "test.flushTasks", [this](const Json&) {
        const size_t ran = tasks_.RunDue(Clock::now(), std::chrono::milliseconds(2000), [] { return Clock::now(); });
        return Json{ { "ran", ran }, { "pending", tasks_.Pending() } };
    });
    router_.Add("test", "test.runMenu", [this](const Json& params) {
        return Json{ { "ran", menus_.Run(params.at("id").get<std::string>()) } };
    }, Json{ { "id", "string" } });
    // The clipboard's text; with set, replaces it first (scenarios put back
    // what was there before they ran).
    router_.Add("test", "test.clipboard", [](const Json& params) {
        if (params.contains("set")) platform::SetClipboardText(params.at("set").get<std::string>());
        const auto text = platform::ClipboardText();
        return Json{ { "text", text ? Json(*text) : Json(nullptr) } };
    }, Json{ { "set?", "string" } });
    // The input hook: whether it is in, and the last wheel events it handled.
    router_.Add("test", "test.input", [this](const Json&) { return inputs_.StatsJson(); });
    // A wheel message posted to Illustrator's own canvas or panel window,
    // through the queue the hook watches; no real mouse or key moves.
    router_.Add("test", "test.wheel", [](const Json& params) {
        const WindowKind kind = KindFromName(params.at("window").get<std::string>());
        unsigned mods = 0;
        for (const auto& k : params.value("modifiers", Json::array())) {
            if (k == "Ctrl") mods |= kModCtrl;
            if (k == "Shift") mods |= kModShift;
        }
        std::string error;
        if (!platform::PostTestWheel(kind, params.at("delta").get<int>(), params.value("horizontal", false), mods, error)) {
            throw MethodError("unavailable", error, "window");
        }
        return Json{ { "posted", true } };
    }, Json{ { "window", "string" }, { "delta", "integer" }, { "horizontal?", "boolean" }, { "modifiers?", "array" } });
    // A pointer-down over a kind of window, handed to the modules' pointer
    // handlers as the hook would (an HTML panel's click cannot be posted:
    // its window belongs to the CEP process).
    router_.Add("test", "test.pointer", [this](const Json& params) {
        PointerEvent e;
        e.window = KindFromName(params.at("window").get<std::string>());
        e.button = params.value("button", 0);
        e.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        return Json{ { "delivered", inputs_.InjectPointer(e) } };
    }, Json{ { "window", "string" }, { "button?", "integer" } });
    router_.Add("test", "test.menu", [this](const Json& params) {
        return Json{ { "item", menus_.Describe(params.at("id").get<std::string>()) } };
    }, Json{ { "id", "string" } });

    // An edit through EditHost, as a module makes one: a new top layer with
    // the given title, now or at the next idle tick, in an undo mode.
    router_.Add("test", "test.edit", [this](const Json& params) {
        const std::string mode = params.at("mode").get<std::string>();
        UndoMode undo = UndoMode::Normal;
        if (mode == "merge") undo = UndoMode::MergeWithUser;
        else if (mode == "silent") undo = UndoMode::Silent;
        else if (mode != "normal") throw MethodError("invalid", "mode must be normal, merge or silent", "mode");
        AILayerSuite* layers = suites_.Core().layer;
        const std::string title = params.at("title").get<std::string>();
        const auto insert = [layers, title] {
            AILayerHandle layer = nullptr;
            if (layers->InsertLayer(nullptr, kPlaceAboveAll, &layer) == kNoErr && layer) {
                layers->SetLayerTitle(layer, ai::UnicodeString::FromUTF8(title));
            }
        };
        const bool now = params.value("now", false);
        if (now) edits_.Run("test", "PowerToys Test Edit", insert, undo);
        else edits_.Defer("test", "PowerToys Test Edit", insert, undo);
        WakeTimer();
        return Json{ { "mode", mode }, { "deferred", !now } };
    }, Json{ { "mode", "string" }, { "title", "string" }, { "now?", "boolean" } });

    // A decorative layer at the bottom of the active document, tagged as
    // the given module's.
    router_.Add("test", "test.decorate", [this](const Json& params) {
        AILayerSuite* layers = suites_.Core().layer;
        AILayerHandle layer = nullptr;
        if (!docs_.Active() || layers->InsertLayer(nullptr, kPlaceBelowAll, &layer) != kNoErr || !layer) {
            throw MethodError("unavailable", "no layer could be added", "title");
        }
        layers->SetLayerTitle(layer, ai::UnicodeString::FromUTF8(params.at("title").get<std::string>()));
        return Json{ { "tagged", docs_.MarkDecorative(layer, params.at("owner").get<std::string>()) } };
    }, Json{ { "title", "string" }, { "owner", "string" } });

    // The active document's top-level layers, with their decorative tags.
    router_.Add("test", "test.layers", [this](const Json&) {
        AILayerSuite* layers = suites_.Core().layer;
        Json list = Json::array();
        ai::int32 count = 0;
        if (docs_.Active()) layers->CountLayers(&count);
        for (ai::int32 i = 0; i < count; ++i) {
            AILayerHandle layer = nullptr;
            if (layers->GetNthLayer(i, &layer) != kNoErr || !layer) continue;
            ai::UnicodeString title;
            layers->GetLayerTitle(layer, title);
            std::string owner;
            const bool decorative = docs_.IsDecorative(layer, &owner);
            list.push_back(Json{ { "title", title.as_UTF8() }, { "decorative", decorative }, { "owner", owner } });
        }
        AIBoolean modified = false;
        if (docs_.Active()) suites_.Core().document->GetDocumentModified(&modified);
        return Json{ { "layers", std::move(list) }, { "modified", static_cast<bool>(modified) } };
    });
#endif
}

} // namespace ipt::host
