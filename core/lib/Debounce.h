// The task scheduler behind ctx.Tasks() and ctx.Edits().Defer: one-shot,
// debounced and periodic work, each owned by a module so it can be cancelled
// when the module is switched off. The host runs it from an idle timer with a
// time budget per tick; the clock is passed in, so tests control time.
#pragma once

#include <ipt/Tasks.h>

#include "lib/Safety.h"

#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <string>

namespace ipt {

class TaskScheduler {
public:
    using Fn = std::function<void()>;
    // Runs one task for its owner; the host guards module code here.
    using Invoker = std::function<void(const std::string& owner, const Fn& fn)>;

    TaskId Defer(const std::string& owner, Fn fn, TimePoint now);
    TaskId After(const std::string& owner, std::chrono::milliseconds delay, Fn fn, TimePoint now);
    // Replaces a pending task with the same owner and key, and restarts its delay.
    TaskId Debounce(const std::string& owner, const std::string& key, std::chrono::milliseconds delay, Fn fn,
                    TimePoint now);
    TaskId Every(const std::string& owner, std::chrono::milliseconds period, Fn fn, TimePoint now);

    bool Cancel(TaskId id);
    size_t CancelOwner(const std::string& owner);

    void SetInvoker(Invoker invoker) { invoker_ = std::move(invoker); }

    // Runs tasks due at now, oldest first, until the budget is spent; at
    // least one task runs per call. Tasks scheduled while running wait for
    // the next call. Returns how many ran.
    size_t RunDue(TimePoint now, std::chrono::milliseconds budget, const std::function<TimePoint()>& clock);

    bool HasPending() const { return !tasks_.empty(); }
    size_t Pending() const { return tasks_.size(); }
    size_t PendingFor(const std::string& owner) const;
    std::optional<TimePoint> NextDue() const;

private:
    struct Task {
        std::string owner;
        std::string key; // debounce key, or empty
        TimePoint due;
        std::chrono::milliseconds period{ 0 }; // zero for one-shot
        Fn fn;
    };
    TaskId Add(Task task);

    std::map<TaskId, Task> tasks_;
    TaskId nextId_ = 1;
    Invoker invoker_;
};

} // namespace ipt
