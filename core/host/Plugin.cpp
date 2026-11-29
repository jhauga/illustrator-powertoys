#include "host/Plugin.h"

#include "host/AppContextGuard.h"
#include "host/EmbeddedModules.h"

#include "lib/Files.h"

#include "platform/MainLoop.h"
#include "platform/Paths.h"

#include <ipt/SdkInfo.h>
#include <ipt/Version.h>

#include "IAIUnicodeString.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <exception>
#include <set>

namespace ipt::host {
namespace {

using namespace std::chrono_literals;

constexpr const char* kCore = "core";
// Idle timer period, in the SDK's 60ths of a second: 50 ms.
constexpr ai::int32 kTimerTicks = 3;
constexpr auto kTickBudget = 20ms;
constexpr auto kSentinelDelay = 10s;
// After a window opens, the idle timer drains CSXS requests that arrive off
// the main thread; it gives up after this long if none ever do.
constexpr auto kBridgeWatch = 30s;

// Sent once CEP has started; before that PlugPlug takes no listener and opens
// no window. In Illustrator 30 it comes some 20 seconds after startup.
constexpr const char* kCepReadyNotifier = "AI CSXS PlugPlug Setup Complete";
constexpr auto kBridgeRetryFor = 120s;

constexpr const char* kBundleId = "com.illustratorpowertoys";

#ifdef _WIN32
constexpr const char* kPlatform = "windows";
#else
constexpr const char* kPlatform = "macos";
#endif

// The core's own settings, validated like a module's.
const char* const kCoreSchema = R"([
  { "key": "logLevel", "type": "enum", "label": "Log detail", "advanced": true, "default": "info",
    "options": [ { "value": "error", "label": "Errors only" }, { "value": "warn", "label": "Warnings" },
                 { "value": "info", "label": "Normal" }, { "value": "debug", "label": "Everything" } ] },
  { "key": "theme", "type": "enum", "label": "Theme", "default": "followIllustrator",
    "options": [ { "value": "followIllustrator", "label": "Follow Illustrator" },
                 { "value": "light", "label": "Light" }, { "value": "dark", "label": "Dark" } ] },
  { "key": "showWelcome", "type": "boolean", "label": "Show the welcome page", "default": true },
  { "key": "showExperimental", "type": "boolean", "label": "Show experimental settings", "default": false,
    "advanced": true },
  { "key": "allowUntestedHosts", "type": "boolean", "default": false, "advanced": true,
    "label": "Run unofficial modules on Illustrator versions they were not tested with" },
  { "key": "allowInputHooks", "type": "boolean", "default": true, "advanced": true,
    "label": "Let modules watch the mouse wheel and clicks",
    "help": "Scroll Boost and Swatch Guard need it. Off removes the one hook PowerToys puts on Illustrator's input." }
])";

// SP and AI errors are four-character codes such as '!IMP'.
std::string ErrorText(SPErr error) {
    const auto u = static_cast<unsigned int>(error);
    const char code[5] = { static_cast<char>((u >> 24) & 0xFF), static_cast<char>((u >> 16) & 0xFF),
                           static_cast<char>((u >> 8) & 0xFF), static_cast<char>(u & 0xFF), '\0' };
    for (int i = 0; i < 4; ++i) {
        if (code[i] < 0x20 || code[i] >= 0x7F) return std::to_string(error);
    }
    return "'" + std::string(code) + "'";
}

// "20261128-035012" for names of set-aside files.
std::string FileStamp() {
    const std::string stamp = LocalLogTime().stamp; // 2026-11-28T03:50:12.345
    std::string out;
    for (char c : stamp.substr(0, 19)) {
        if (c == 'T') out += '-';
        else if (c >= '0' && c <= '9') out += c;
    }
    return out;
}

} // namespace

Json Plugin::CoreSchemaJson() { return Json::parse(kCoreSchema); }

Plugin& Plugin::Get() {
    static Plugin plugin;
    return plugin;
}

// ---------------------------------------------------------------------------
// Startup and shutdown

ASErr Plugin::Startup(SPInterfaceMessage* message) {
    const auto began = Clock::now();
    basic_ = message->d.basic;
    self_ = message->d.self;

    paths_.settingsDir = platform::SettingsDirectory();
    paths_.logsDir = platform::LogsDirectory();
    paths_.documentsDir = platform::DocumentsDirectory();
    log_ = std::make_unique<ipt::Log>(ipt::Log::Options{ paths_.logsDir });
    log_->Prune();

    std::string failedSuite;
    const SPErr error = suites_.AcquireCore(basic_, failedSuite);
    if (error) {
        Log(LogLevel::Error, kCore, "startup failed: Illustrator refused " + failedSuite + " (" + ErrorText(error) + ")");
        return error;
    }
    const auto& core = suites_.Core();
    host_.major = core.runtime->GetAppMajorVersion();
    host_.minor = core.runtime->GetAppMinorVersion();
    host_.revision = core.runtime->GetAppRevisionVersion();

    safeMode_ = DecideSafeMode(files::Exists(paths_.SentinelFile()), files::Exists(paths_.SafeModeFile()),
                               platform::EnvironmentValue("IPT_SAFE_MODE") == "1");

    settings_ = std::make_unique<SettingsStore>(paths_.SettingsFile());
    std::vector<SettingsError> schemaErrors;
    settings_->SetCoreSchema(SettingsSchema::Parse(Json::parse(kCoreSchema), &schemaErrors));
    state_ = std::make_unique<StateStore>(paths_.StateFile());

    InitHosts();
    if (!platform::StartMainLoopQueue()) {
        Log(LogLevel::Warn, kCore, "no event-loop queue; deferred edits will have no undo step of their own");
    }
    LoadModules();

    const auto report = settings_->Load(FileStamp());
    for (const auto& note : report.notes) Log(LogLevel::Warn, kCore, "settings: " + note);
    if (!report.backupPath.empty()) Log(LogLevel::Warn, kCore, "unreadable settings set aside as " + report.backupPath);
    if (report.needsSave) SaveSettings();
    ApplyCoreSettings();
    if (!state_->Load(FileStamp())) Log(LogLevel::Warn, kCore, "state.json was unreadable and was set aside");
    for (auto& [id, services] : services_) services->SetSettings(settings_->Values(id));

    // Menus and notifiers: the SDK takes them only now, while starting up.
    menus_.CreatePowerToysSubmenu();
    AddCoreMenus();
    AddCoreNotifiers();
    registry_.RegisterAll();
    RegisterCoreMethods();
    StartBridge();
    menus_.Seal();
    notifiers_.Seal();
    inputs_.Seal();

    // The sentinel goes down before any module runs, and comes away once
    // Illustrator has been idle for a while: still there at the next start
    // means this start never settled.
    WriteSentinel();
    const GateContext gate = Gate();
    for (Registry::Record* record : registry_.Records()) {
        if (settings_->Enabled(record->info.id)) registry_.Enable(record->info.id, gate);
    }
    notifiers_.UpdateActive();
    UpdateInput();

    if (core.access->AcquirePlugin(self_, &selfAccess_) != kNoErr) {
        Log(LogLevel::Warn, kCore, "could not keep the plug-in loaded");
    }
    if (core.timer->AddTimer(self_, "IllustratorPowerToys Tasks", kTimerTicks, &timer_) == kNoErr) {
        core.timer->SetTimerActive(timer_, false);
    } else {
        Log(LogLevel::Error, kCore, "could not add the idle timer; deferred work will not run");
    }
    tasks_.Defer(kCore, [this] { tasks_.After(kCore, kSentinelDelay, [this] { RemoveSentinel(); }, Clock::now()); },
                 Clock::now());
    WakeTimer();

    started_ = true;
    // What the plug-in adds to Illustrator's start (budget: under 300 ms).
    startup_.pluginMs = std::chrono::duration<double, std::milli>(Clock::now() - began).count();
    Log(LogLevel::Info, kCore,
        std::string("startup ") + IPT_VERSION_STRING + " host " + host_.ToString() + " " + kPlatform + " sdk-api " +
            IPT_SDK_API_VERSION + " modules " + std::to_string(registry_.Count()) + " safe-mode " + ToString(safeMode_) +
            " in " + std::to_string(static_cast<int>(startup_.pluginMs)) + " ms");
    return kNoErr;
}

void Plugin::InitHosts() {
    const auto& core = suites_.Core();
    const auto isActive = [this](const std::string& owner) { return IsActive(owner); };
    const auto invoke = [this](const std::string& owner, const char* what, const std::function<void()>& call) {
        InvokeOwner(owner, what, call);
    };
    const auto log = [this](LogLevel level, const std::string& owner, const std::string& text) { Log(level, owner, text); };

    menus_.Init(self_, core.menu, { isActive, invoke, log });

    NotifierHost::Hooks notifierHooks;
    notifierHooks.isActive = isActive;
    notifierHooks.invoke = invoke;
    notifierHooks.log = log;
    notifierHooks.describe = [this](Notice& notice) {
        notice.document = docs_.Active();
    };
    notifierHooks.personalize = [this](const std::string& owner, Notice& notice) { notice.selfInflicted = edits_.EchoOf(owner); };
    notifierHooks.dispatching = [this](bool inside, bool write) { edits_.SetDispatching(inside, write); };
    notifierHooks.undoEnded = [this] { WakeTimer(); };
    notifiers_.Init(self_, core.notifier, notifierHooks);

    docs_.Init(core.document, core.documentList, core.layer, core.art, core.dictionary);

    EditHost::Hooks editHooks;
    editHooks.invoke = invoke;
    editHooks.defer = [this](const std::string& owner, std::function<void()> fn) { return Defer(owner, std::move(fn)); };
    editHooks.wake = [this] { WakeTimer(); };
    editHooks.log = [this](LogLevel level, const std::string& text) { Log(level, kCore, text); };
    editHooks.isActive = isActive;
    editHooks.post = [this](std::function<void(bool)> work) {
        return platform::PostToMainLoop([this, work = std::move(work)] {
            if (!started_ || shutdownDone_) return;
            // A context already open means this turn of the loop is inside
            // Illustrator's own work: the edit waits (no context of ours).
            if (suites_.Core().appContext->DoesAppContextExist()) {
                work(true); // nothing of the SDK is called on this path
                return;
            }
            {
                AppContextGuard context(suites_.Core().appContext, self_);
                work(false);
            }
            if (edits_.TakeKeepClean()) KeepClean();
            // The edit's notices arrive while its context closes; after that a
            // change is the person's again, even before the next idle tick
            // (a script can make one at once). The idle timer is still
            // ticking: it stays on while edits are on their way.
            edits_.EndIdleTick();
        });
    };
    editHooks.modal = [this] {
        AIWindowRef window = nullptr;
        if (suites_.Core().appContext->GetPlatformAppWindow(&window) != kNoErr) window = nullptr;
        return platform::HostIsModal(reinterpret_cast<void*>(window));
    };
    edits_.Init(core.undo, core.document, editHooks);

    tasks_.SetInvoker([this](const std::string& owner, const TaskScheduler::Fn& fn) { InvokeOwner(owner, "task", fn); });

    InputHost::Hooks inputHooks;
    inputHooks.isActive = isActive;
    inputHooks.log = log;
    inputs_.Init(inputHooks, generated::kWindowClassesJson, files::Join(paths_.settingsDir, "window-classes.json"));

    router_.SetOwnerActive(isActive);
    router_.SetInvoker([this](const std::string& owner, const std::function<Json()>& call) -> Json {
        if (owner == kCore || owner == "test") return call();
        try {
            return call();
        } catch (const MethodError&) {
            throw; // an answer, not a failure
        } catch (const std::exception& e) {
            registry_.RecordFailure(owner, "bridge method", e.what());
            throw;
        } catch (...) {
            registry_.RecordFailure(owner, "bridge method", "unknown exception");
            throw;
        }
    });

    Registry::Hooks registryHooks;
    registryHooks.now = [] { return Clock::now(); };
    registryHooks.log = log;
    registryHooks.stateChanged = [this](const std::string& id, ModuleState state) {
        events_.Push("core.moduleStateChanged", Json{ { "module", id }, { "state", ToString(state) } });
        if (started_) {
            notifiers_.UpdateActive();
            UpdateInput();
        }
    };
    registryHooks.cleanup = [this](const std::string& id) {
        tasks_.CancelOwner(id);
        docs_.ClearOwner(id);
    };
    registry_.SetHooks(registryHooks);
}

void Plugin::LoadModules() {
    using generated::kEmbeddedModuleCount;
    using generated::kEmbeddedModules;
    const auto& factories = detail::RegisteredModules();
    std::set<std::string> manifestIds;

    for (size_t i = 0; i < kEmbeddedModuleCount; ++i) {
        const auto& embedded = kEmbeddedModules[i];
        if (!embedded.id) continue;
        const Json manifest = Json::parse(embedded.manifestJson, nullptr, false);
        ParsedManifest parsed = ParseManifest(manifest);
        if (!parsed.info.id.empty()) manifestIds.insert(parsed.info.id);
        if (!parsed.errors.empty()) {
            for (const auto& e : parsed.errors) Log(LogLevel::Error, embedded.id, "module.json: " + e);
            continue;
        }
        for (const auto& e : parsed.schemaErrors) Log(LogLevel::Warn, embedded.id, "settings schema: " + e);

        const auto factory = std::find_if(factories.begin(), factories.end(),
                                          [&](const detail::RegisteredModule& m) { return m.id == parsed.info.id; });
        if (factory == factories.end()) {
            Log(LogLevel::Error, parsed.info.id, "module.json has no module class registered with that id");
            continue;
        }
        std::unique_ptr<IModule> module;
        try {
            module = factory->factory();
        } catch (const std::exception& e) {
            Log(LogLevel::Error, parsed.info.id, std::string("could not be created: ") + e.what());
            continue;
        }

        const IModule* raw = module.get();
        ModuleSettingsSpec spec;
        spec.id = parsed.info.id;
        spec.schema = parsed.schema;
        spec.settingsVersion = parsed.info.settingsVersion;
        spec.defaultEnabled = parsed.info.defaultEnabled;
        spec.migrate = [raw](int from, Json old) { return raw->MigrateSettings(from, std::move(old)); };

        const std::string id = parsed.info.id;
        std::string error;
        if (!registry_.Add(parsed.info, parsed.schema, std::move(module), &error)) {
            Log(LogLevel::Error, id, error);
            continue;
        }
        settings_->AddModule(std::move(spec));
        // Its CEP windows, from ui.extensions (tools/gen-manifest.mjs puts the
        // same list in the CEP manifest).
        if (const auto& ui = registry_.Find(id)->info.ui; ui.contains("extensions") && ui["extensions"].is_array()) {
            for (const auto& ext : ui["extensions"]) {
                if (ext.is_object() && ext.contains("id") && ext["id"].is_string()) {
                    const std::string name = ext["id"].get<std::string>();
                    windows_[name] = std::string(kBundleId) + "." + name;
                }
            }
        }
        auto services = std::make_unique<ModuleServices>(*this, registry_.Find(id)->info);
        registry_.AttachContext(id, &services->Context());
        services_[id] = std::move(services);
    }
    for (const auto& m : factories) {
        if (!manifestIds.count(m.id)) Log(LogLevel::Error, m.id, "registered without a module.json; not loaded");
    }
}

void Plugin::AddCoreMenus() {
    // The settings window arrives with the CEP shell; until then these items
    // are in place but greyed.
    const auto openSettings = [this] {
        std::string error;
        if (!OpenWindow("settings", error)) Log(LogLevel::Error, kCore, "the settings window did not open: " + error);
    };
    menus_.Add(kCore, { "core.settings", MenuAnchor::PreferencesGroup, "PowerToys Settings…", {}, openSettings, {} });
    menus_.Add(kCore, { "core.settings-window", MenuAnchor::PowerToysSubmenu, "Settings…", {}, openSettings, {} });
}

void Plugin::TidyDecorative() {
    const DocHost::Tidy tidy = docs_.RemoveDecorative([this](const std::string& owner) { return registry_.IsActive(owner); });
    if (tidy.removed || tidy.adopted || tidy.recolored) {
        Log(LogLevel::Info, kCore, "tidied the document for modules that are off: removed " + std::to_string(tidy.removed) +
                                       " decorative layer(s), kept " + std::to_string(tidy.adopted) +
                                       " holding art as ordinary layers, put back " + std::to_string(tidy.recolored) + " layer color(s)");
    }
}

void Plugin::AddCoreNotifiers() {
    const auto refreshDocs = [this](const Notice&) {
        for (const DocId closed : docs_.Refresh()) {
            events_.Push("core.documentChanged", Json{ { "closed", closed } });
        }
        events_.Push("core.documentChanged", Json{ { "active", docs_.Active() } });
    };
    for (const char* name : { notifiers::DocumentChanged, notifiers::DocumentOpened, notifiers::DocumentNew,
                              notifiers::DocumentClosed }) {
        notifiers_.Subscribe(kCore, name, refreshDocs);
    }
    // A saved file can hold a decorative layer or a recolored one (a
    // background Save keeps what the write notifiers take out, S6), and a
    // module switched off leaves them in documents behind the front one:
    // they go when the document opens or comes forward while the module is
    // off. Silent: nobody should undo housekeeping. The layers are read at
    // idle time, not in the notifier: these notifiers also come while
    // Illustrator is still making a new document.
    const auto keep = [this](const std::string& owner) { return registry_.IsActive(owner); };
    for (const char* name : { notifiers::DocumentOpened, notifiers::DocumentChanged }) {
        notifiers_.Subscribe(kCore, name, [this, keep](const Notice&) {
            Debounce(kCore, "tidy", 0, [this, keep] {
                if (docs_.NeedsTidy(keep)) edits_.Defer(kCore, {}, [this] { TidyDecorative(); }, UndoMode::Silent);
            });
        });
    }
    // Registered so DuringUndo() can tell modules about undo and redo.
    for (const char* name : { notifiers::BeforeUndo, notifiers::AfterUndo, notifiers::BeforeRedo, notifiers::AfterRedo }) {
        notifiers_.Subscribe(kCore, name, [](const Notice&) {});
    }
    notifiers_.Subscribe(kCore, notifiers::ApplicationStarted, [this](const Notice&) {
        const auto began = Clock::now();
        Log(LogLevel::Debug, kCore, "application started");
        docs_.Refresh();
        RetryBridge(); // in case CEP's own notice never comes
        startup_.startedMs = std::chrono::duration<double, std::milli>(Clock::now() - began).count();
    });
    notifiers_.Subscribe(kCore, kCepReadyNotifier, [this](const Notice&) { OnCepReady(true); });
    notifiers_.Subscribe(kCore, notifiers::ApplicationActivated, [this](const Notice&) { ReloadSettingsIfChanged(); });
    notifiers_.Subscribe(kCore, notifiers::ApplicationShutdown, [this](const Notice&) { PrepareShutdown(); });
}

void Plugin::PrepareShutdown() {
    if (shutdownDone_) return;
    shutdownDone_ = true;
    registry_.ShutdownAll();
    inputs_.Shutdown();
    csxs_.Stop();
    platform::StopMainLoopQueue();
    if (state_ && state_->Dirty()) {
        std::string error;
        if (!state_->Save(&error)) Log(LogLevel::Error, kCore, "state.json not saved: " + error);
    }
    RemoveSentinel();
    Log(LogLevel::Info, kCore, "shutdown");
}

ASErr Plugin::Shutdown() {
    if (!started_) return kNoErr;
    PrepareShutdown();
    const auto& core = suites_.Core();
    if (timer_ && core.timer) core.timer->SetTimerActive(timer_, false);
    if (selfAccess_ && core.access) core.access->ReleasePlugin(selfAccess_);
    selfAccess_ = nullptr;
    started_ = false;
    suites_.ReleaseAll();
    return kNoErr;
}

// ---------------------------------------------------------------------------
// Messages

ASErr Plugin::OnMenu(const char* selector, AIMenuMessage* message) {
    if (std::strcmp(selector, kSelectorAIGoMenuItem) == 0) menus_.Go(message->menuItem);
    else if (std::strcmp(selector, kSelectorAIUpdateMenuItem) == 0) menus_.Update(message->menuItem);
    return kNoErr;
}

ASErr Plugin::OnNotifier(AINotifierMessage* message) {
    notifiers_.Handle(message);
    return kNoErr;
}

ASErr Plugin::OnTimer(AITimerMessage* message) {
    if (message->timer != timer_) return kNoErr;
    csxs_.Drain();
    inputs_.ReportFailures();
    edits_.Resume();
    tasks_.RunDue(Clock::now(), kTickBudget, [] { return Clock::now(); });
    edits_.EndIdleTick();
    notifiers_.EndIdleTick();
    if (!tasks_.HasPending() && !edits_.InFlight() && timerActive_) {
        suites_.Core().timer->SetTimerActive(timer_, false);
        timerActive_ = false;
    }
    return kNoErr;
}

ASErr Plugin::OnScriptMessage(const char* selector, AIScriptMessage* message) {
    if (std::strcmp(selector, "ipt.request") != 0) return kNoErr;
    std::string response;
    try {
        response = router_.Handle(message->inParam.as_UTF8());
    } catch (const std::exception& e) {
        Log(LogLevel::Error, kCore, std::string("request failed: ") + e.what());
        response = R"({"v":1,"kind":"response","id":null,"ok":false,"error":{"code":"internal","message":"The request failed."}})";
    }
    message->outParam = ai::UnicodeString::FromUTF8(response);
    WakeTimer(); // a request may have scheduled work
    return kNoErr;
}

// ---------------------------------------------------------------------------
// The bridge over CSXS, and our windows

void Plugin::StartBridge(bool cepReady) {
    if (csxs_.Running()) return;
    const bool started = csxs_.Start(
        [this](std::string_view request) {
            std::string response = router_.Handle(request);
            WakeTimer();
            return response;
        },
        [this](const std::function<void()>& work) {
            AppContextGuard context(suites_.Core().appContext, self_);
            QuietContext();
            work();
        },
        [this, cepReady](bool error, const std::string& text) {
            // Until CEP has started, failing to listen is expected; RetryBridge
            // reports it if CEP never starts.
            if (error && !cepReady) return;
            Log(error ? LogLevel::Error : LogLevel::Info, kCore, text);
        });
    if (started) {
        events_.SetListener([this](const Json& envelope) { csxs_.SendEvent(envelope); });
        Log(LogLevel::Info, kCore, "bridge listening over CSXS");
    }
}

void Plugin::OnCepReady(bool fromNotice) {
    const auto began = Clock::now();
    StartBridge(fromNotice);
    startup_.cepReadyMs = (std::max)(startup_.cepReadyMs, std::chrono::duration<double, std::milli>(Clock::now() - began).count());
    if (!csxs_.Running()) return;
    if (bridgeRetry_) {
        tasks_.Cancel(bridgeRetry_);
        bridgeRetry_ = 0;
    }
    const std::vector<std::string> waiting = std::move(pendingWindows_);
    pendingWindows_.clear();
    for (const auto& name : waiting) {
        std::string error;
        if (!OpenWindow(name, error)) Log(LogLevel::Error, kCore, "the " + name + " window did not open: " + error);
    }
}

void Plugin::RetryBridge() {
    if (csxs_.Running() || bridgeRetry_) return;
    bridgeRetryUntil_ = Clock::now() + kBridgeRetryFor;
    bridgeRetry_ = tasks_.Every(kCore, 2000ms, [this] {
        OnCepReady();
        if (!csxs_.Running() && Clock::now() > bridgeRetryUntil_) {
            tasks_.Cancel(bridgeRetry_);
            bridgeRetry_ = 0;
            Log(LogLevel::Error, kCore, "CEP did not start within two minutes; PowerToys windows cannot open");
        }
    }, Clock::now());
    WakeTimer();
}

bool Plugin::OpenWindow(const std::string& name, std::string& error, bool* queued) {
    if (queued) *queued = false;
    const auto it = windows_.find(name);
    if (it == windows_.end()) {
        error = "there is no window \"" + name + "\"";
        return false;
    }
    StartBridge();
    if (!csxs_.Running()) {
        // CEP has not finished starting: open the window when it has.
        if (std::find(pendingWindows_.begin(), pendingWindows_.end(), name) == pendingWindows_.end()) {
            pendingWindows_.push_back(name);
        }
        RetryBridge();
        Log(LogLevel::Info, kCore, "the " + name + " window opens once CEP has started");
        if (queued) *queued = true;
        return true;
    }
    if (!csxs_.OpenExtension(it->second, error)) return false;
    windowOpened_ = Clock::now();
    WatchBridge();
    return true;
}

void* Plugin::AppWindow() const {
    AIWindowRef window = nullptr;
    if (!started_ || suites_.Core().appContext->GetPlatformAppWindow(&window) != kNoErr) return nullptr;
    return reinterpret_cast<void*>(window);
}

bool Plugin::OpenSettings(const std::string& page, std::string& error) {
    const bool known = page == "general" || registry_.Find(page) != nullptr;
    if (!known) {
        error = "there is no settings page \"" + page + "\"";
        return false;
    }
    openPage_ = page;
    openPageAt_ = Clock::now();
    if (!OpenWindow("settings", error)) return false;
    events_.Push("core.showPage", Json{ { "page", page } });
    return true;
}

std::string Plugin::TakeOpenPage() {
    std::string page;
    if (!openPage_.empty() && Clock::now() - openPageAt_ < 30s) page = openPage_;
    openPage_.clear();
    return page;
}

void Plugin::WatchBridge() {
    if (bridgeWatch_) return;
    bridgeWatch_ = tasks_.Every(kCore, 100ms, [this] {
        csxs_.Drain();
        // Requests on the main thread need no watching; stop once that is
        // clear, or when none came off it for a while after a window opened.
        if (!csxs_.SeenOffThread() && Clock::now() - windowOpened_ > kBridgeWatch) {
            tasks_.Cancel(bridgeWatch_);
            bridgeWatch_ = 0;
        }
    }, Clock::now());
    WakeTimer();
}

// ---------------------------------------------------------------------------
// Helpers

void Plugin::Log(LogLevel level, const std::string& owner, std::string_view message) {
    if (log_) log_->Write(level, owner, message);
}

bool Plugin::IsActive(const std::string& owner) const {
    return owner == kCore || owner == "test" || registry_.IsActive(owner);
}

void Plugin::InvokeOwner(const std::string& owner, const char* what, const std::function<void()>& call) {
    if (owner == kCore || owner == "test") {
        try {
            call();
        } catch (const std::exception& e) {
            Log(LogLevel::Error, kCore, std::string(what) + " failed: " + e.what());
        } catch (...) {
            Log(LogLevel::Error, kCore, std::string(what) + " failed with an unknown exception");
        }
        return;
    }
    registry_.Invoke(owner, what, call);
}

GateContext Plugin::Gate() const {
    GateContext gate;
    gate.safeMode = safeMode_ != SafeModeReason::None;
    gate.host = host_;
    gate.allowUntestedHosts = settings_ && settings_->Core().value("allowUntestedHosts", false);
    gate.hostConfirmed = [this](const std::string& id) {
        const Json confirmed = state_ ? state_->Get(kCore, "confirmedHosts") : Json();
        return confirmed.is_object() && confirmed.contains(id) && confirmed[id] == host_.major;
    };
    return gate;
}

void Plugin::WakeTimer() {
    if (!timer_ || timerActive_) return;
    if (suites_.Core().timer && suites_.Core().timer->SetTimerActive(timer_, true) == kNoErr) timerActive_ = true;
}

void Plugin::ScheduleStateSave() {
    tasks_.Debounce(kCore, "state.save", 1000ms,
                    [this] {
                        std::string error;
                        if (state_->Dirty() && !state_->Save(&error)) Log(LogLevel::Error, kCore, "state.json not saved: " + error);
                    },
                    Clock::now());
    WakeTimer();
}

void Plugin::WriteSentinel() {
    if (paths_.settingsDir.empty()) return;
    std::string error;
    if (!files::WriteAtomic(paths_.SentinelFile(), IPT_VERSION_STRING "\n", &error)) {
        Log(LogLevel::Warn, kCore, "could not write the startup sentinel: " + error);
        return;
    }
    sentinelWritten_ = true;
}

void Plugin::RemoveSentinel() {
    if (!paths_.settingsDir.empty() && files::Exists(paths_.SentinelFile())) files::Remove(paths_.SentinelFile());
}

void Plugin::SaveSettings() {
    std::string error;
    if (!settings_->Save(&error)) Log(LogLevel::Error, kCore, "settings.json not saved: " + error);
}

void Plugin::ApplyCoreSettings() {
    if (const auto level = ParseLogLevel(settings_->Core().value("logLevel", std::string("info")))) log_->SetLevel(*level);
    if (started_) UpdateInput();
}

// Illustrator marks a document changed a moment after an edit has ended
// (about a tenth of a second later), so a Silent edit's "it was clean"
// is made good for a second afterwards. Never over a change of the
// person's: a new undo step, or another document, ends the watch.
void Plugin::KeepClean() {
    const auto& core = suites_.Core();
    AppContextGuard context(core.appContext, self_); // every SDK call here, the timer's too
    AIDocumentHandle doc = nullptr;
    ai::int32 past = 0, future = 0;
    if (core.document->GetDocument(&doc) != kNoErr || !doc) return;
    core.undo->CountTransactions(&past, &future);
    keepClean_ = { doc, past, Clock::now() + 1000ms };
    if (keepCleanTask_) return;
    keepCleanTask_ = tasks_.Every(kCore, 50ms, [this] {
        const auto& c = suites_.Core();
        AIDocumentHandle now = nullptr;
        ai::int32 past = 0, future = 0;
        // Nothing is asked of a document that has closed or gone to the back.
        bool over = Clock::now() > keepClean_.until || c.document->GetDocument(&now) != kNoErr || !now ||
                    now != keepClean_.document;
        if (!over) over = c.undo->CountTransactions(&past, &future) != kNoErr || past != keepClean_.past;
        if (!over) {
            AIBoolean modified = false;
            if (c.document->GetDocumentModified(&modified) == kNoErr && modified) c.document->SetDocumentModified(false);
            return;
        }
        tasks_.Cancel(keepCleanTask_);
        keepCleanTask_ = 0;
    }, Clock::now());
    WakeTimer();
}

void Plugin::UpdateInput() {
    inputs_.Update(!settings_ || settings_->Core().value("allowInputHooks", true));
}

void Plugin::ReloadSettingsIfChanged() {
    if (!settings_ || !settings_->ChangedOnDisk()) return;
    std::map<std::string, std::pair<bool, Json>> before;
    for (const auto& [id, services] : services_) before[id] = { settings_->Enabled(id), settings_->Values(id) };
    const auto report = settings_->Load(FileStamp());
    for (const auto& note : report.notes) Log(LogLevel::Warn, kCore, "settings: " + note);
    Log(LogLevel::Info, kCore, "settings.json changed on disk; reloaded");
    ApplyCoreSettings();
    for (auto& [id, services] : services_) {
        const Json& values = settings_->Values(id);
        if (values != before[id].second) {
            const Settings previous = services->CurrentSettings();
            services->SetSettings(values);
            if (registry_.IsActive(id)) {
                ModuleServices* s = services.get();
                registry_.Invoke(id, "settings", [&] {
                    registry_.Find(id)->module->OnSettingsChanged(s->Context(), s->CurrentSettings(), previous);
                });
            }
            events_.Push("core.settingsChanged", Json{ { "module", id } });
        }
        const bool enabled = settings_->Enabled(id);
        if (enabled != before[id].first) {
            if (enabled) registry_.Enable(id, Gate());
            else registry_.Disable(id);
        }
    }
    notifiers_.UpdateActive();
}

// ---------------------------------------------------------------------------
// For module services

void Plugin::SetStatus(const std::string& owner, StatusLevel level, std::string message) {
    registry_.SetStatus(owner, level, std::move(message));
    events_.Push("core.moduleStateChanged", Json{ { "module", owner } });
}

bool Plugin::AddMenu(const std::string& owner, const MenuItemSpec& item) { return menus_.Add(owner, item); }

bool Plugin::Subscribe(const std::string& owner, std::string_view name, std::function<void(const Notice&)> handler) {
    return notifiers_.Subscribe(owner, std::string(name), std::move(handler));
}

TaskId Plugin::Defer(const std::string& owner, std::function<void()> fn) {
    const TaskId id = tasks_.Defer(owner, std::move(fn), Clock::now());
    WakeTimer();
    return id;
}

// A context the core pushes for a bridge request or a Soon task starts
// silent: Illustrator settles a selection's groups and layers, and marks a
// document changed, a moment after the edit that changed them, inside
// whatever context comes next; in a standard one that made an undo step
// of nothing a person did. An edit in it (ctx.Edits().Run) sets its own
// kind.
void Plugin::QuietContext() {
    if (suites_.Core().undo) suites_.Core().undo->SetKind(kAISilentUndoContext);
}

// A delayed message of our own window's, then the module's work in an app
// context the core pushes, as posted edits are. Inside Illustrator's own
// work (a context already open) it waits a little and looks again.
void Plugin::Soon(const std::string& owner, int milliseconds, std::function<void()> fn) {
    // 0: a plain posted message, which no timer throttling reaches; it runs
    // once the notices of the change in hand have all come.
    const auto run = [this, owner, fn] { RunSoon(owner, fn); };
    if (milliseconds <= 0 ? platform::PostToMainLoop(run) : platform::PostToMainLoopAfter(milliseconds, run)) return;
    After(owner, milliseconds, std::move(fn)); // no window of our own: the idle timer, late or not
}

void Plugin::RunSoon(const std::string& owner, const std::function<void()>& fn) {
    if (!started_ || shutdownDone_ || !IsActive(owner)) return;
    if (suites_.Core().appContext->DoesAppContextExist()) {
        ++soon_.waited;
        platform::PostToMainLoopAfter(20, [this, owner, fn] { RunSoon(owner, fn); });
        return;
    }
    ++soon_.ran;
    {
        AppContextGuard context(suites_.Core().appContext, self_);
        QuietContext();
        InvokeOwner(owner, "task", fn);
    }
    // As after a posted edit: an edit's notices arrive while its context
    // closes, and after that a change is the person's again.
    if (edits_.EchoActive()) edits_.EndIdleTick();
}

TaskId Plugin::After(const std::string& owner, int milliseconds, std::function<void()> fn) {
    const TaskId id = tasks_.After(owner, std::chrono::milliseconds(milliseconds), std::move(fn), Clock::now());
    WakeTimer();
    return id;
}

TaskId Plugin::Debounce(const std::string& owner, std::string key, int milliseconds, std::function<void()> fn) {
    const TaskId id = tasks_.Debounce(owner, key, std::chrono::milliseconds(milliseconds), std::move(fn), Clock::now());
    WakeTimer();
    return id;
}

TaskId Plugin::Every(const std::string& owner, int milliseconds, std::function<void()> fn) {
    const TaskId id = tasks_.Every(owner, std::chrono::milliseconds(milliseconds), std::move(fn), Clock::now());
    WakeTimer();
    return id;
}

void Plugin::Cancel(TaskId id) { tasks_.Cancel(id); }

bool Plugin::AddMethod(const std::string& owner, std::string method, Bridge::Handler handler, Json shape,
                       MethodOptions options) {
    const std::string name = method;
    if (!router_.Add(owner, std::move(method), std::move(handler), std::move(shape), options.bulk)) {
        Log(LogLevel::Error, owner, "bridge method " + name + " not added: it must be named " + owner +
                                        ".<name> and not be taken");
        return false;
    }
    return true;
}

void Plugin::Emit(const std::string& owner, const std::string& topic, Json payload) {
    if (topic.compare(0, owner.size() + 1, owner + ".") != 0) {
        Log(LogLevel::Error, owner, "event " + topic + " not sent: topics must start with " + owner + ".");
        return;
    }
    events_.Push(topic, std::move(payload));
}

std::string Plugin::FolderPath(Folder folder) const {
    switch (folder) {
    case Folder::Settings: return paths_.settingsDir;
    case Folder::Logs: return paths_.logsDir;
    case Folder::Documents: return paths_.documentsDir;
    case Folder::Snapshots: return paths_.DefaultSnapshotsDir();
    }
    return {};
}

Json Plugin::StateGet(const std::string& owner, std::string_view key) const {
    return state_ ? state_->Get(owner, key) : Json();
}

void Plugin::StateSet(const std::string& owner, std::string_view key, Json value) {
    if (!state_) return;
    state_->Set(owner, key, std::move(value));
    if (state_->Dirty()) ScheduleStateSave();
}

void Plugin::StateErase(const std::string& owner, std::string_view key) {
    if (!state_) return;
    state_->Erase(owner, key);
    if (state_->Dirty()) ScheduleStateSave();
}

} // namespace ipt::host
