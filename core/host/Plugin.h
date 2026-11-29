// The plug-in: owns the core's services, runs the startup and shutdown
// sequence, and turns SDK messages into calls on them.
#pragma once

#include <ipt/Bridge.h>
#include <ipt/Menus.h>
#include <ipt/Platform.h>
#include <ipt/Status.h>

#include "lib/Debounce.h"
#include "lib/Log.h"
#include "lib/Paths.h"
#include "lib/Registry.h"
#include "lib/Router.h"
#include "lib/Safety.h"
#include "lib/SettingsStore.h"

#include "host/CsxsTransport.h"
#include "host/DocHost.h"
#include "host/EditHost.h"
#include "host/InputHost.h"
#include "host/MenuHost.h"
#include "host/ModuleServices.h"
#include "host/NotifierHost.h"
#include "host/Suites.h"

#include "AIScriptMessage.h"
#include "AITimer.h"
#include "SPInterf.h"

#include <map>
#include <memory>
#include <string>
#include <string_view>

namespace ipt::host {

class Plugin {
public:
    static Plugin& Get();

    ASErr Startup(SPInterfaceMessage* message);
    ASErr Shutdown();
    ASErr OnMenu(const char* selector, AIMenuMessage* message);
    ASErr OnNotifier(AINotifierMessage* message);
    ASErr OnTimer(AITimerMessage* message);
    ASErr OnScriptMessage(const char* selector, AIScriptMessage* message);
    bool Started() const { return started_; }

    // --- For module services ------------------------------------------------
    void Log(LogLevel level, const std::string& owner, std::string_view message);
    void SetStatus(const std::string& owner, StatusLevel level, std::string message);
    bool AddMenu(const std::string& owner, const MenuItemSpec& item);
    bool RunMenuItem(const std::string& id) { return menus_.RunItem(id); }
    // The SDK's platform app window (an HWND or NSWindow), or null.
    void* AppWindow() const;
    bool Subscribe(const std::string& owner, std::string_view name, std::function<void(const Notice&)> handler);
    TaskId Defer(const std::string& owner, std::function<void()> fn);
    TaskId After(const std::string& owner, int milliseconds, std::function<void()> fn);
    void Soon(const std::string& owner, int milliseconds, std::function<void()> fn);
    void QuietContext();
    void RunSoon(const std::string& owner, const std::function<void()>& fn);
    struct {
        int ran = 0, waited = 0; // waited: found Illustrator inside its own work, looked again
    } soon_;
    // The plug-in's own time at startup: its Startup message, Illustrator's
    // started notice, and the bridge's start once CEP is up.
    struct {
        double pluginMs = 0, startedMs = 0, cepReadyMs = 0;
    } startup_;
    TaskId Debounce(const std::string& owner, std::string key, int milliseconds, std::function<void()> fn);
    TaskId Every(const std::string& owner, int milliseconds, std::function<void()> fn);
    void Cancel(TaskId id);
    EditHost& Edits() { return edits_; }
    DocHost& Docs() { return docs_; }
    InputHost& Inputs() { return inputs_; }
    bool AddMethod(const std::string& owner, std::string method, Bridge::Handler handler, Json shape, MethodOptions options = {});
    void Emit(const std::string& owner, const std::string& topic, Json payload);
    // Opens one of our CEP windows by name ("settings"); false with a reason.
    // Before CEP has finished starting, the window is queued and opens as
    // soon as it has; queued says so.
    bool OpenWindow(const std::string& name, std::string& error, bool* queued = nullptr);
    bool OpenSettings(const std::string& page, std::string& error);
    // The page a module asked the settings window to show, for the window's
    // core.hello once it has opened; it stays asked for 30 seconds.
    std::string TakeOpenPage();
    const void* Suite(const char* name, int version) { return suites_.Get(name, version); }
    std::string HostVersionString() const { return host_.ToString(); }
    int HostMajor() const { return host_.major; }
    SPPluginRef Self() const { return self_; }
    std::string FolderPath(Folder folder) const;
    std::string ExpandPath(std::string_view value) const { return ExpandPathTokens(value, paths_); }
    Json StateGet(const std::string& owner, std::string_view key) const;
    void StateSet(const std::string& owner, std::string_view key, Json value);
    void StateErase(const std::string& owner, std::string_view key);

private:
    Plugin() = default;

    void InitHosts();
    void LoadModules();
    void AddCoreMenus();
    void AddCoreNotifiers();
    void TidyDecorative();
    void RegisterCoreMethods();
    void PrepareShutdown();
    void StartBridge(bool cepReady = false);
    void OnCepReady(bool fromNotice = false);
    void RetryBridge();
    void WatchBridge();

    GateContext Gate() const;
    bool IsActive(const std::string& owner) const;
    void InvokeOwner(const std::string& owner, const char* what, const std::function<void()>& call);
    void WakeTimer();
    void ScheduleStateSave();
    void WriteSentinel();
    void RemoveSentinel();

    Json ModuleJson(const Registry::Record& record) const;
    static Json CoreSchemaJson();
    Json SetEnabled(const std::string& id, bool enabled);
    Json ApplyPatch(const std::string& id, const Json& patch);
    void SaveSettings();
    void ApplyCoreSettings();
    void ReloadSettingsIfChanged();
    void UpdateInput();
    void KeepClean();

    SPBasicSuite* basic_ = nullptr;
    SPPluginRef self_ = nullptr;
    SPAccessRef selfAccess_ = nullptr;
    Suites suites_;
    HostVersion host_;
    CorePaths paths_;
    std::unique_ptr<ipt::Log> log_;
    std::unique_ptr<SettingsStore> settings_;
    std::unique_ptr<StateStore> state_;
    SafeModeReason safeMode_ = SafeModeReason::None;
    bool sentinelWritten_ = false; // by this start; it comes away once Illustrator has settled

    Registry registry_;
    std::map<std::string, std::unique_ptr<ModuleServices>, std::less<>> services_;
    Router router_;
    EventQueue events_;
    TaskScheduler tasks_;
    MenuHost menus_;
    NotifierHost notifiers_;
    DocHost docs_;
    EditHost edits_;
    InputHost inputs_;
    CsxsTransport csxs_;
    TaskId bridgeWatch_ = 0;
    TaskId bridgeRetry_ = 0;
    Clock::time_point bridgeRetryUntil_{};
    std::vector<std::string> pendingWindows_;
    // The CEP windows the core opens, by the name the UI and menus use.
    std::map<std::string, std::string> windows_{ { "settings", "com.illustratorpowertoys.settings" } };
    Clock::time_point windowOpened_{};
    std::string openPage_;
    Clock::time_point openPageAt_{};
    struct {
        AIDocumentHandle document = nullptr;
        ai::int32 past = 0;
        Clock::time_point until{};
    } keepClean_;
    TaskId keepCleanTask_ = 0;

    AITimerHandle timer_ = nullptr;
    bool timerActive_ = false;
    bool started_ = false;
    bool shutdownDone_ = false;
};

} // namespace ipt::host
