#include "lib/Debounce.h"

#include <algorithm>
#include <vector>

namespace ipt {

TaskId TaskScheduler::Add(Task task) {
    const TaskId id = nextId_++;
    tasks_.emplace(id, std::move(task));
    return id;
}

TaskId TaskScheduler::Defer(const std::string& owner, Fn fn, TimePoint now) {
    return Add({ owner, {}, now, std::chrono::milliseconds(0), std::move(fn) });
}

TaskId TaskScheduler::After(const std::string& owner, std::chrono::milliseconds delay, Fn fn, TimePoint now) {
    return Add({ owner, {}, now + delay, std::chrono::milliseconds(0), std::move(fn) });
}

TaskId TaskScheduler::Debounce(const std::string& owner, const std::string& key, std::chrono::milliseconds delay,
                               Fn fn, TimePoint now) {
    for (auto it = tasks_.begin(); it != tasks_.end();) {
        if (!key.empty() && it->second.owner == owner && it->second.key == key) it = tasks_.erase(it);
        else ++it;
    }
    return Add({ owner, key, now + delay, std::chrono::milliseconds(0), std::move(fn) });
}

TaskId TaskScheduler::Every(const std::string& owner, std::chrono::milliseconds period, Fn fn, TimePoint now) {
    if (period.count() < 1) period = std::chrono::milliseconds(1);
    return Add({ owner, {}, now + period, period, std::move(fn) });
}

bool TaskScheduler::Cancel(TaskId id) { return tasks_.erase(id) > 0; }

size_t TaskScheduler::CancelOwner(const std::string& owner) {
    size_t n = 0;
    for (auto it = tasks_.begin(); it != tasks_.end();) {
        if (it->second.owner == owner) {
            it = tasks_.erase(it);
            ++n;
        } else {
            ++it;
        }
    }
    return n;
}

size_t TaskScheduler::RunDue(TimePoint now, std::chrono::milliseconds budget, const std::function<TimePoint()>& clock) {
    std::vector<std::pair<TimePoint, TaskId>> due;
    for (const auto& [id, task] : tasks_) {
        if (task.due <= now) due.push_back({ task.due, id });
    }
    std::sort(due.begin(), due.end());

    const TimePoint start = clock ? clock() : now;
    size_t ran = 0;
    for (const auto& [when, id] : due) {
        (void)when;
        if (ran > 0 && clock && clock() - start >= budget) break;
        const auto it = tasks_.find(id);
        if (it == tasks_.end()) continue; // cancelled by an earlier task
        Task task = it->second;
        if (task.period.count() > 0) {
            // Next run one period on, or one period from now if it fell behind.
            it->second.due = std::max(task.due + task.period, now + task.period);
        } else {
            tasks_.erase(it);
        }
        ++ran;
        if (invoker_) invoker_(task.owner, task.fn);
        else task.fn();
    }
    return ran;
}

size_t TaskScheduler::PendingFor(const std::string& owner) const {
    return static_cast<size_t>(
        std::count_if(tasks_.begin(), tasks_.end(), [&](const auto& t) { return t.second.owner == owner; }));
}

std::optional<TimePoint> TaskScheduler::NextDue() const {
    std::optional<TimePoint> next;
    for (const auto& [id, task] : tasks_) {
        (void)id;
        if (!next || task.due < *next) next = task.due;
    }
    return next;
}

} // namespace ipt
