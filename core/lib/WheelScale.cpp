#include "lib/WheelScale.h"

#include <cmath>

namespace ipt {

WheelScaler::Slot& WheelScaler::For(std::uintptr_t target) {
    Slot* oldest = &slots_[0];
    for (Slot& s : slots_) {
        if (s.used && s.target == target) {
            s.used = ++clock_;
            return s;
        }
        if (s.used < oldest->used) oldest = &s;
    }
    *oldest = Slot{ target, 0.0, ++clock_ };
    return *oldest;
}

int WheelScaler::Scale(int delta, double factor, std::uintptr_t target) {
    Slot& slot = For(target);
    if (delta == 0) return 0;
    if (factor == 1.0 || !std::isfinite(factor) || factor <= 0.0) {
        slot.rest = 0;
        return delta;
    }
    // A change of direction starts afresh: a leftover the other way is stale.
    if ((slot.rest > 0 && delta < 0) || (slot.rest < 0 && delta > 0)) slot.rest = 0;
    const double exact = delta * factor + slot.rest;
    double whole = std::trunc(exact);
    slot.rest = exact - whole;
    if (whole > kMax) {
        whole = kMax;
        slot.rest = 0;
    } else if (whole < kMin) {
        whole = kMin;
        slot.rest = 0;
    }
    return static_cast<int>(whole);
}

} // namespace ipt
