// The host side of a module: Register, Enable and Disable. Copy this folder to
// modules/<new-id>/, rename the class, and change the id in
// IPT_REGISTER_MODULE to match module.json.

#include <ipt/Module.h>
#include <ipt/ModuleContext.h>

#include "logic/TemplateLogic.h"

namespace {

class TemplateModule final : public ipt::IModule {
public:
    // Once at startup, enabled or not: declare menus, notifier subscriptions
    // and bridge methods here. The SDK accepts menus only during startup.
    void Register(ipt::ModuleContext& ctx) override {
        ctx.Menus().Add({ .id = "template.say-hello",
                          .anchor = ipt::MenuAnchor::PowerToysSubmenu,
                          .label = "Template: Say Hello",
                          .run = [this, &ctx] { SayHello(ctx); } });

        ctx.Bridge().Handle("template.runCount",
            [this](const nlohmann::json&) { return nlohmann::json{ { "runCount", runCount_ } }; });
    }

    // Start working. Document work goes through ctx.Tasks() and ctx.Edits().
    void Enable(ipt::ModuleContext& ctx) override {
        runCount_ = ctx.State().Get<int>("runCount", 0);
        ctx.Status().Ok();
    }

    // Stop working and leave no trace in open documents or in the process.
    void Disable(ipt::ModuleContext& ctx) override {
        ctx.State().Set("runCount", runCount_);
    }

private:
    void SayHello(ipt::ModuleContext& ctx) {
        ++runCount_;
        const auto& settings = ctx.Settings();
        const std::string name = ctx.Docs().HasActive() ? ctx.Docs().ActiveName() : std::string();
        ctx.Log().Info(ipt::template_module::BuildGreeting(
            settings.Get<std::string>("greeting"), name, runCount_,
            settings.Get<bool>("showCount")));
    }

    int runCount_ = 0;
};

} // namespace

IPT_REGISTER_MODULE(TemplateModule, "template")
