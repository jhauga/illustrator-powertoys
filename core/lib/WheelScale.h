// Scaling wheel deltas without losing small ones to rounding: what a scaled
// delta leaves over is kept, per target window, for that window's next
// event in the same direction. Fixed storage, so the input hook can use it.
#pragma once

#include <array>
#include <cstdint>

namespace ipt {

class WheelScaler {
public:
    // delta times factor, plus what is left over from earlier events for the
    // same target, rounded toward zero, held within a 16-bit wheel delta.
    int Scale(int delta, double factor, std::uintptr_t target);
    void Reset() { slots_ = {}; }

    static constexpr int kMax = 32767;
    static constexpr int kMin = -32768;

private:
    struct Slot {
        std::uintptr_t target = 0;
        double rest = 0;
        std::uint32_t used = 0;
    };
    Slot& For(std::uintptr_t target);

    std::array<Slot, 8> slots_{};
    std::uint32_t clock_ = 0;
};

} // namespace ipt
