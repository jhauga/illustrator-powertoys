// Scroll Boost: faster wheel and trackpad scrolling inside Illustrator, by
// scaling each wheel event before Illustrator handles it. The hook is the
// core's (ctx.Input()); this module only decides the factor, in the hook,
// from settings it keeps at hand. Unofficial: an Illustrator version it was
// not tested with waits for the person's OK.

#include <ipt/Module.h>
#include <ipt/ModuleContext.h>

#include "logic/Boost.h"

namespace {

namespace sb = ipt::scroll_boost;

class ScrollBoostModule final : public ipt::IModule {
public:
    void Register(ipt::ModuleContext& ctx) override {
        // In the hook: no SDK, no allocation, no logging. The booster reads
        // only what Enable and OnSettingsChanged gave it.
        ctx.Input().OnWheel([this](const ipt::WheelEvent& e) { return booster_.Decide(e); });

        ctx.Bridge().Handle("scroll-boost.state", [this, &ctx](const nlohmann::json&) {
            const sb::Config& c = booster_.Current();
            return nlohmann::json{ { "hook", ctx.Input().Active() }, { "multiplier", c.multiplier },
                                   { "keys", c.keys }, { "speed", booster_.CurrentSpeed() },
                                   { "scope", c.scope == sb::Scope::Everywhere ? "everywhere" : "allExceptCanvas" } };
        });
    }

    void Enable(ipt::ModuleContext& ctx) override {
        booster_.Set(sb::ConfigFrom(ctx.Settings().Values()));
        ctx.Status().Ok();
        hookShown_ = 1;
        // The core installs the hook once this module is on, and takes it
        // away while Let modules watch the mouse wheel and clicks is off:
        // the page follows it.
        ctx.Tasks().After(500, [this, &ctx] { ShowHookStatus(ctx); });
        ctx.Tasks().Every(1000, [this, &ctx] { ShowHookStatus(ctx); });
    }

    void Disable(ipt::ModuleContext&) override {
        // The core removes the hook when no module on needs it.
    }

    void OnSettingsChanged(ipt::ModuleContext& ctx, const ipt::Settings& now, const ipt::Settings&) override {
        booster_.Set(sb::ConfigFrom(now.Values()));
        (void)ctx;
    }

private:
    void ShowHookStatus(ipt::ModuleContext& ctx) {
        const int on = ctx.Input().Active() ? 1 : 0;
        if (on == hookShown_) return;
        hookShown_ = on;
        if (on) ctx.Status().Ok();
        else ctx.Status().Warning("Scrolling is not boosted: the input hook is off (General > Advanced > Let modules watch "
                                  "the mouse wheel and clicks) or the system refused it.");
    }

    sb::Booster booster_;
    int hookShown_ = 1; // what the page shows: 1 the hook is on, 0 the warning
};

} // namespace

IPT_REGISTER_MODULE(ScrollBoostModule, "scroll-boost")
