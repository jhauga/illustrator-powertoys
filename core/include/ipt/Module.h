// The interface every module implements, and the one-line registration at the
// bottom of each module's .cpp file.
#pragma once

#include <ipt/Json.h>
#include <ipt/Settings.h>

#include <memory>
#include <string>
#include <vector>

namespace ipt {

class ModuleContext;

// The parsed module.json.
struct ModuleInfo {
    std::string id;
    std::string name;
    std::string summary;
    std::string stability = "stable"; // stable, beta, experimental
    bool unofficial = false;          // relies on behavior outside the SDK
    bool defaultEnabled = false;
    int settingsVersion = 1;
    std::vector<std::string> testedHosts; // "30.x", "30.8.x", "30.8.2"
    std::string docs;                     // docs page slug
    Json settings = Json::array();        // the settings schema, as written
    Json ui = Json::object();
};

class IModule {
public:
    virtual ~IModule() = default;

    // Once at startup, enabled or not. Declare menus, notifier subscriptions
    // and bridge methods. No document access. (The SDK only accepts menus and
    // notifiers during startup.)
    virtual void Register(ModuleContext& ctx) = 0;

    // Start working. At startup when enabled, and whenever switched on.
    // Document work goes through ctx.Tasks() and ctx.Edits(), never inline.
    virtual void Enable(ModuleContext& ctx) = 0;

    // Stop working and undo every side effect left in open documents and in
    // the process.
    virtual void Disable(ModuleContext& ctx) = 0;

    // Validated settings changed while enabled.
    virtual void OnSettingsChanged(ModuleContext& /*ctx*/, const Settings& /*now*/, const Settings& /*before*/) {}

    // Upgrades stored settings from an older settingsVersion. Pure; unit-tested.
    virtual Json MigrateSettings(int /*fromVersion*/, Json old) const { return old; }

    // Illustrator is quitting. Release platform resources only.
    virtual void Shutdown(ModuleContext& /*ctx*/) {}
};

namespace detail {

using ModuleFactory = std::unique_ptr<IModule> (*)();

struct RegisteredModule {
    std::string id;
    ModuleFactory factory;
};

// Every module compiled into the plug-in, in registration order.
std::vector<RegisteredModule>& RegisteredModules();

struct ModuleRegistration {
    ModuleRegistration(const char* id, ModuleFactory factory) {
        RegisteredModules().push_back({ id, factory });
    }
};

} // namespace detail
} // namespace ipt

// One line at the bottom of each module's .cpp file. Module sources are
// compiled straight into the plug-in, so the linker keeps this object.
#define IPT_REGISTER_MODULE(ClassName, ModuleId)                                             \
    static ::ipt::detail::ModuleRegistration ipt_module_registration_##ClassName(            \
        ModuleId, []() -> std::unique_ptr<::ipt::IModule> { return std::make_unique<ClassName>(); });
