// The module registry: manifests, the lifecycle (Register, Enable, Disable,
// Shutdown), the host-version gate, safe mode, and the failure budget. No
// exception from a module gets past it.
#pragma once

#include <ipt/Json.h>
#include <ipt/Log.h>
#include <ipt/Module.h>
#include <ipt/ModuleContext.h>
#include <ipt/SettingsSchema.h>
#include <ipt/Status.h>

#include "lib/Safety.h"
#include "lib/Version.h"

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ipt {

enum class ModuleState {
    Off,       // switched off
    On,        // enabled and working
    Suspended, // switched off for the session after repeated errors
    SafeMode,  // would be on, but this session is in safe mode
    Gated,     // unofficial, and this Illustrator version is untested
    Failed,    // Register threw, so the module cannot run this session
};
const char* ToString(ModuleState state);

struct ParsedManifest {
    ModuleInfo info;
    SettingsSchema schema;
    std::vector<std::string> errors; // a manifest with errors is not loaded
    std::vector<std::string> schemaErrors; // entries left out of the schema
};
ParsedManifest ParseManifest(const Json& manifest);

struct GateContext {
    bool safeMode = false;
    std::optional<HostVersion> host;
    bool allowUntestedHosts = false;
    std::function<bool(const std::string& id)> hostConfirmed;
};

class Registry {
public:
    struct Hooks {
        std::function<TimePoint()> now;
        std::function<void(LogLevel, const std::string& module, const std::string& message)> log;
        std::function<void(const std::string& id, ModuleState state)> stateChanged;
        // After a module stops: cancel its tasks and anything else it left.
        std::function<void(const std::string& id)> cleanup;
    };

    struct Record {
        ModuleInfo info;
        SettingsSchema schema;
        std::unique_ptr<IModule> module;
        ModuleContext* context = nullptr;
        ModuleState state = ModuleState::Off;
        bool registered = false;
        FailureBudget budget;
        StatusLevel statusLevel = StatusLevel::Ok;
        std::string statusMessage;
        std::string lastError;
    };

    void SetHooks(Hooks hooks) { hooks_ = std::move(hooks); }

    bool Add(ModuleInfo info, SettingsSchema schema, std::unique_ptr<IModule> module, std::string* error = nullptr);
    void AttachContext(const std::string& id, ModuleContext* context);
    Record* Find(std::string_view id);
    const Record* Find(std::string_view id) const;
    std::vector<Record*> Records(); // in id order
    size_t Count() const { return records_.size(); }

    // Register on every module, before any is enabled.
    void RegisterAll();
    struct EnableResult {
        bool ok = false;
        ModuleState state = ModuleState::Off;
        std::string reason;
    };
    EnableResult Enable(const std::string& id, const GateContext& gate);
    bool Disable(const std::string& id);
    void ShutdownAll();

    bool IsActive(std::string_view id) const;

    // Runs module code with its exceptions caught and counted. Skipped, and
    // false, when requireActive and the module is not on.
    bool Invoke(const std::string& id, std::string_view what, const std::function<void()>& fn, bool requireActive = true);
    // Counts an exception that the caller caught (the router rethrows it).
    void RecordFailure(const std::string& id, std::string_view what, const std::string& message);

    void SetStatus(const std::string& id, StatusLevel level, std::string message);
    // Clears a suspension so the module can be switched on again.
    void ResetBudget(const std::string& id);

private:
    void Log(LogLevel level, const std::string& id, const std::string& message) const;
    TimePoint Now() const;
    void SetState(Record& record, ModuleState state);
    void Suspend(Record& record);

    std::map<std::string, Record, std::less<>> records_;
    Hooks hooks_;
};

} // namespace ipt
