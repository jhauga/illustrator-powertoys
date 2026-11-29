#include "Boost.h"

#include <algorithm>
#include <cmath>

namespace ipt::scroll_boost {
namespace {
constexpr unsigned kAllModifiers = kModCtrl | kModShift | kModAlt | kModCmd;
constexpr double kTau = 0.15;   // seconds the speed is weighted over
constexpr double kGap = 0.5;    // a longer pause starts from rest
constexpr double kMinStep = 0.001;
} // namespace

unsigned MaskOf(const std::vector<std::string>& keys) {
    unsigned mask = 0;
    for (const auto& k : keys) {
        if (k == "Ctrl") mask |= kModCtrl;
        else if (k == "Shift") mask |= kModShift;
        else if (k == "Alt") mask |= kModAlt;
        else if (k == "Cmd") mask |= kModCmd;
    }
    return mask;
}

Config ConfigFrom(const Json& s) {
    Config c;
    c.multiplier = s.value("multiplier", 2.0);
    c.activation = s.value("activation", std::string("modifier")) == "acceleration" ? Activation::Acceleration : Activation::Modifier;
    const auto keys = s.find("modifierKeys");
    if (keys != s.end() && keys->is_array()) {
        std::vector<std::string> names;
        for (const auto& k : *keys) {
            if (k.is_string()) names.push_back(k.get<std::string>());
        }
        c.keys = MaskOf(names);
    }
    c.consumeModifier = s.value("consumeModifier", true);
    c.threshold = s.value("accelerationThreshold", 10.0);
    c.ramp = s.value("accelerationRamp", std::string("linear")) == "step" ? Ramp::Step : Ramp::Linear;
    c.scope = s.value("scope", std::string("allExceptCanvas")) == "everywhere" ? Scope::Everywhere : Scope::AllExceptCanvas;
    c.horizontal = s.value("horizontal", true);
    return c;
}

bool InScope(Scope scope, WindowKind window) {
    switch (window) {
    case WindowKind::Menu:
    case WindowKind::Dialog: return false; // never inside a menu or a modal dialog
    case WindowKind::Canvas: return scope == Scope::Everywhere;
    default: return true;
    }
}

double Speed::Add(double lines, double seconds) {
    const double dt = last_ < 0 ? kGap : std::clamp(seconds - last_, kMinStep, kGap);
    if (last_ >= 0 && seconds - last_ > kGap) value_ = 0; // a pause: from rest again
    last_ = seconds;
    const double now = std::fabs(lines) / dt;
    const double weight = 1.0 - std::exp(-dt / kTau);
    value_ += weight * (now - value_);
    return value_;
}

void Speed::Reset() {
    value_ = 0;
    last_ = -1;
}

double RampFactor(double multiplier, double threshold, Ramp ramp, double speed) {
    if (threshold <= 0 || speed < threshold) return 1.0;
    if (ramp == Ramp::Step) return multiplier;
    return std::min(multiplier, 1.0 + (multiplier - 1.0) * (speed - threshold) / threshold);
}

void Booster::Set(const Config& config) {
    config_ = config;
    speed_.Reset();
    locked_ = false;
}

WheelResult Booster::Fresh(const WheelEvent& e, double speed) const {
    WheelResult r;
    if (config_.activation == Activation::Modifier) {
        if (config_.keys != 0 && (e.modifiers & kAllModifiers) == config_.keys) {
            r.factor = config_.multiplier;
            if (config_.consumeModifier) r.removeModifiers = config_.keys;
        }
    } else {
        r.factor = RampFactor(config_.multiplier, config_.threshold, config_.ramp, speed);
    }
    return r;
}

WheelResult Booster::Decide(const WheelEvent& e) {
    if (e.horizontal && !config_.horizontal) return {};
    if (!InScope(config_.scope, e.window)) return {};
    const double speed = speed_.Add(e.lines, e.seconds);
    switch (e.phase) {
    case WheelPhase::Began:
        lockedResult_ = Fresh(e, speed);
        locked_ = true;
        return lockedResult_;
    case WheelPhase::Changed:
    case WheelPhase::Ended:
    case WheelPhase::Momentum:
        return locked_ ? lockedResult_ : Fresh(e, speed);
    case WheelPhase::MomentumEnded: {
        const WheelResult r = locked_ ? lockedResult_ : Fresh(e, speed);
        locked_ = false;
        return r;
    }
    case WheelPhase::None: break;
    }
    return Fresh(e, speed);
}

} // namespace ipt::scroll_boost
