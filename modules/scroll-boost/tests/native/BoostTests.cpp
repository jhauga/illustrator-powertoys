#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include "../../native/logic/Boost.h"

using namespace ipt;
using namespace ipt::scroll_boost;
using Catch::Approx;

namespace {

WheelEvent Notch(unsigned modifiers = 0, WindowKind window = WindowKind::Panel, double seconds = 0) {
    WheelEvent e;
    e.delta = 120;
    e.lines = 3;
    e.modifiers = modifiers;
    e.window = window;
    e.seconds = seconds;
    return e;
}

Booster Make(Config c = {}) {
    Booster b;
    b.Set(c);
    return b;
}

} // namespace

TEST_CASE("modifier keys: exactly the set held", "[scroll-boost]") {
    Booster b = Make();
    CHECK(b.Decide(Notch()).factor == 1.0);
    const WheelResult held = b.Decide(Notch(kModCtrl));
    CHECK(held.factor == 2.0);
    CHECK(held.removeModifiers == kModCtrl); // consumeModifier: the panel sees a plain scroll
    CHECK(b.Decide(Notch(kModCtrl | kModShift)).factor == 1.0); // more keys than the set

    Config two;
    two.keys = MaskOf({ "Shift", "Ctrl" });
    Booster both = Make(two);
    CHECK(both.Decide(Notch(kModCtrl | kModShift)).factor == 2.0); // order never mattered
    CHECK(both.Decide(Notch(kModCtrl)).factor == 1.0);

    Config keep;
    keep.consumeModifier = false;
    CHECK(Make(keep).Decide(Notch(kModCtrl)).removeModifiers == 0);
}

TEST_CASE("scope: the canvas only with everywhere; never menus or dialogs", "[scroll-boost]") {
    Booster b = Make();
    CHECK(b.Decide(Notch(kModCtrl, WindowKind::Canvas)).factor == 1.0);
    CHECK(b.Decide(Notch(kModCtrl, WindowKind::Toolbar)).factor == 2.0);
    CHECK(b.Decide(Notch(kModCtrl, WindowKind::Other)).factor == 2.0);
    CHECK(b.Decide(Notch(kModCtrl, WindowKind::Dialog)).factor == 1.0);
    CHECK(b.Decide(Notch(kModCtrl, WindowKind::Menu)).factor == 1.0);
    Config every;
    every.scope = Scope::Everywhere;
    CHECK(Make(every).Decide(Notch(kModCtrl, WindowKind::Canvas)).factor == 2.0);
    CHECK(InScope(Scope::AllExceptCanvas, WindowKind::CepPanel)); // though CEP wheel events never arrive on Windows
}

TEST_CASE("horizontal scrolling can be left alone", "[scroll-boost]") {
    Config c;
    c.horizontal = false;
    WheelEvent e = Notch(kModCtrl);
    e.horizontal = true;
    CHECK(Make(c).Decide(e).factor == 1.0);
    CHECK(Make().Decide(e).factor == 2.0);
}

TEST_CASE("speed: lines a second, from rest after a pause", "[scroll-boost]") {
    Speed s;
    const double first = s.Add(3, 10.0);
    CHECK(first < 10); // one notch after a pause is slow
    double v = first;
    for (int i = 1; i <= 10; ++i) v = s.Add(3, 10.0 + i * 0.03); // a notch every 30 ms
    CHECK(v > 60);
    CHECK(s.Add(3, 20.0) < 10); // after a pause, slow again
}

TEST_CASE("acceleration ramps", "[scroll-boost]") {
    CHECK(RampFactor(3, 10, Ramp::Linear, 5) == 1.0);
    CHECK(RampFactor(3, 10, Ramp::Linear, 10) == 1.0);
    CHECK(RampFactor(3, 10, Ramp::Linear, 15) == Approx(2.0));
    CHECK(RampFactor(3, 10, Ramp::Linear, 20) == Approx(3.0));
    CHECK(RampFactor(3, 10, Ramp::Linear, 80) == Approx(3.0));
    CHECK(RampFactor(3, 10, Ramp::Step, 10) == 3.0);
    CHECK(RampFactor(3, 10, Ramp::Step, 9.9) == 1.0);

    Config c;
    c.activation = Activation::Acceleration;
    c.multiplier = 3;
    Booster b = Make(c);
    CHECK(b.Decide(Notch(0, WindowKind::Panel, 1.0)).factor == 1.0); // slow: unchanged
    double f = 1;
    for (int i = 1; i <= 12; ++i) f = b.Decide(Notch(0, WindowKind::Panel, 1.0 + i * 0.02)).factor;
    CHECK(f == Approx(3.0)); // fast: full speed
    CHECK(b.Decide(Notch(kModCtrl, WindowKind::Panel, 1.26)).removeModifiers == 0); // keys are left alone
}

TEST_CASE("a gesture keeps the factor it began with", "[scroll-boost]") {
    Booster b = Make();
    WheelEvent e = Notch(kModCtrl);
    e.phase = WheelPhase::Began;
    CHECK(b.Decide(e).factor == 2.0);
    e.modifiers = 0; // the key let go halfway
    e.phase = WheelPhase::Changed;
    CHECK(b.Decide(e).factor == 2.0);
    e.phase = WheelPhase::Momentum;
    CHECK(b.Decide(e).factor == 2.0);
    e.phase = WheelPhase::MomentumEnded;
    CHECK(b.Decide(e).factor == 2.0);
    e.phase = WheelPhase::None; // a plain wheel afterwards decides afresh
    CHECK(b.Decide(e).factor == 1.0);

    e.phase = WheelPhase::Began; // began without the key: stays unboosted
    CHECK(b.Decide(e).factor == 1.0);
    e.modifiers = kModCtrl;
    e.phase = WheelPhase::Momentum;
    CHECK(b.Decide(e).factor == 1.0);
}

TEST_CASE("settings become a config", "[scroll-boost]") {
    const Config c = ConfigFrom(Json{ { "multiplier", 3.5 }, { "activation", "acceleration" },
                                      { "modifierKeys", Json::array({ "Alt", "Shift" }) }, { "consumeModifier", false },
                                      { "accelerationThreshold", 20 }, { "accelerationRamp", "step" },
                                      { "scope", "everywhere" }, { "horizontal", false } });
    CHECK(c.multiplier == 3.5);
    CHECK(c.activation == Activation::Acceleration);
    CHECK(c.keys == (kModAlt | kModShift));
    CHECK_FALSE(c.consumeModifier);
    CHECK(c.threshold == 20);
    CHECK(c.ramp == Ramp::Step);
    CHECK(c.scope == Scope::Everywhere);
    CHECK_FALSE(c.horizontal);
    CHECK(MaskOf({ "Win", "Ctrl" }) == kModCtrl);
}
