// Scroll Boost's rules without the SDK: one wheel event in, how much to
// scale it out. The core's input hook applies the factor, keeping what
// rounding leaves over (core/lib/WheelScale).
#pragma once

#include <ipt/Input.h>
#include <ipt/Json.h>

#include <string>
#include <vector>

namespace ipt::scroll_boost {

enum class Activation { Modifier, Acceleration };
enum class Ramp { Step, Linear };
enum class Scope { AllExceptCanvas, Everywhere };

struct Config {
    double multiplier = 2.0;
    Activation activation = Activation::Modifier;
    unsigned keys = kModCtrl;    // the modifier set that must be held, exactly
    bool consumeModifier = true; // take those keys off the event Illustrator sees
    double threshold = 10.0;     // lines a second, for Acceleration
    Ramp ramp = Ramp::Linear;
    Scope scope = Scope::AllExceptCanvas;
    bool horizontal = true;
};

// "Ctrl", "Shift", "Alt", "Cmd" as bits; other names are ignored.
unsigned MaskOf(const std::vector<std::string>& keys);
Config ConfigFrom(const Json& settings);

bool InScope(Scope scope, WindowKind window);

// Scrolling speed in lines a second, weighted over about the last 150 ms.
class Speed {
public:
    double Add(double lines, double seconds);
    double Value() const { return value_; }
    void Reset();

private:
    double value_ = 0;
    double last_ = -1;
};

// Acceleration's factor at a speed: 1 below the threshold; Step jumps to
// the multiplier there, Linear climbs to it by twice the threshold.
double RampFactor(double multiplier, double threshold, Ramp ramp, double speed);

class Booster {
public:
    void Set(const Config& config);
    const Config& Current() const { return config_; }
    double CurrentSpeed() const { return speed_.Value(); }

    // A macOS gesture keeps the factor it began with through its momentum,
    // so a flick does not jump when a key is let go halfway.
    WheelResult Decide(const WheelEvent& e);

private:
    WheelResult Fresh(const WheelEvent& e, double speed) const;

    Config config_;
    Speed speed_;
    bool locked_ = false;
    WheelResult lockedResult_;
};

} // namespace ipt::scroll_boost
