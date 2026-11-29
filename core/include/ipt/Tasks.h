// Deferred and periodic work, run from Illustrator's idle time on the main
// thread. Everything a module schedules is cancelled when it is disabled.
#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace ipt {

using TaskId = std::uint64_t;

class Tasks {
public:
    virtual ~Tasks() = default;
    // At the next idle tick.
    virtual TaskId Defer(std::function<void()> fn) = 0;
    // Once, after the delay.
    virtual TaskId After(int milliseconds, std::function<void()> fn) = 0;
    // Once, milliseconds after the last call with the same key.
    virtual TaskId Debounce(std::string key, int milliseconds, std::function<void()> fn) = 0;
    // Repeatedly, every milliseconds.
    virtual TaskId Every(int milliseconds, std::function<void()> fn) = 0;
    // Once, after the delay, from the event loop rather than Illustrator's
    // idle timer, which slows to seconds while Illustrator is in the
    // background; for what must keep time, such as a panel following the
    // document. It runs in an app context of its own, only while the module
    // is on, and cannot be cancelled: fn checks whether it is still wanted.
    // 0 is the next turn of the event loop: Windows slows the timers of a
    // program in the background (to a second or so), but not its messages.
    // An edit made in it (ctx.Edits().Run) is one undo step of its own, as
    // a posted edit is.
    virtual void Soon(int milliseconds, std::function<void()> fn) = 0;
    virtual void Cancel(TaskId id) = 0;
};

} // namespace ipt
