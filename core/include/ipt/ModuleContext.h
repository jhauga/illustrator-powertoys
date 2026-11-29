// Everything a module asks the core for. Modules never call PlugPlug, install
// their own OS hooks, or read the settings file; they go through this.
#pragma once

#include <ipt/Bridge.h>
#include <ipt/Docs.h>
#include <ipt/Edits.h>
#include <ipt/Host.h>
#include <ipt/Input.h>
#include <ipt/Log.h>
#include <ipt/Menus.h>
#include <ipt/Module.h>
#include <ipt/Notice.h>
#include <ipt/Platform.h>
#include <ipt/Settings.h>
#include <ipt/Status.h>
#include <ipt/Tasks.h>

namespace ipt {

class ModuleContext {
public:
    // The services for one module, owned by the core.
    struct Services {
        const ModuleInfo* info = nullptr;
        const ipt::Settings* settings = nullptr;
        ipt::StateSlice* state = nullptr;
        ModuleLog* log = nullptr;
        ModuleStatus* status = nullptr;
        ipt::Menus* menus = nullptr;
        ipt::Notifiers* notifiers = nullptr;
        ipt::Tasks* tasks = nullptr;
        ipt::Edits* edits = nullptr;
        ipt::Docs* docs = nullptr;
        ipt::Bridge* bridge = nullptr;
        ipt::Host* host = nullptr;
        ipt::Platform* platform = nullptr;
        ipt::Input* input = nullptr;
    };

    explicit ModuleContext(Services services) : s_(services) {}

    const ModuleInfo& Info() const { return *s_.info; }
    const ipt::Settings& Settings() const { return *s_.settings; }
    ipt::StateSlice& State() { return *s_.state; }
    ModuleLog& Log() { return *s_.log; }
    ModuleStatus& Status() { return *s_.status; }
    ipt::Menus& Menus() { return *s_.menus; }
    ipt::Notifiers& Notifiers() { return *s_.notifiers; }
    ipt::Tasks& Tasks() { return *s_.tasks; }
    ipt::Edits& Edits() { return *s_.edits; }
    ipt::Docs& Docs() { return *s_.docs; }
    ipt::Bridge& Bridge() { return *s_.bridge; }
    ipt::Host& Host() { return *s_.host; }
    ipt::Platform& Platform() { return *s_.platform; }
    ipt::Input& Input() { return *s_.input; }

private:
    Services s_;
};

} // namespace ipt
