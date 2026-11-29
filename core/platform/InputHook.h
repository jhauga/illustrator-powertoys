// The one OS input hook (win/InputHookWin.cpp, mac/InputMonitorMac.mm):
// wheel events, which it can rescale before Illustrator sees them, and
// pointer presses, each with the kind of window under the pointer. Calls
// into the sink run on the main thread, inside the hook.
#pragma once

#include <ipt/Input.h>

#include "lib/WindowRules.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <string>

namespace ipt::platform {

struct InputSink {
    void* context = nullptr;
    // What to do with a wheel event; must not throw.
    WheelResult (*wheel)(void* context, const WheelEvent& event) = nullptr;
    // The delta as it left the hook, for the record kept for tests.
    void (*applied)(void* context, const WheelEvent& event, const WheelResult& result, double delta) = nullptr;
    void (*pointer)(void* context, const PointerEvent& event) = nullptr;
};

// rules must outlive the hook. False when the system refuses it.
bool StartInputHook(const InputSink& sink, const WindowRules* rules);
void StopInputHook();
bool InputHookRunning();

// The hook's own time for each wheel event, from the message to its delta
// as it leaves (budget: under 50 microseconds). One record for the
// process; the hook runs on the main thread.
struct HookCost {
    std::uint64_t events = 0;
    double lastUs = 0;
    double maxUs = 0;
    double totalUs = 0;
};
inline HookCost& WheelCost() {
    static HookCost cost;
    return cost;
}
// Times the scope it lives in, into WheelCost().
struct WheelTimer {
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    ~WheelTimer() {
        const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count();
        HookCost& c = WheelCost();
        ++c.events;
        c.lastUs = us;
        c.maxUs = (std::max)(c.maxUs, us); // parenthesized: windows.h defines max
        c.totalUs += us;
    }
};

// For test builds: sends a wheel message to Illustrator's own largest visible
// window of a kind, at its middle, through the message queue the hook
// watches (no real mouse or key is involved). False with a reason otherwise.
bool PostTestWheel(WindowKind kind, int delta, bool horizontal, unsigned modifiers, std::string& error);

} // namespace ipt::platform
