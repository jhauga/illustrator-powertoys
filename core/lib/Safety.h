// Safe mode and the per-module failure budget.
#pragma once

#include <chrono>
#include <deque>

namespace ipt {

using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;

enum class SafeModeReason { None, Crash, File, Environment };

const char* ToString(SafeModeReason reason);

// A start that finds the previous start's sentinel still there crashed, or
// was killed, before it settled: this session starts with no module enabled.
// A person can also ask for safe mode with the safe-mode file or
// IPT_SAFE_MODE=1.
SafeModeReason DecideSafeMode(bool sentinelExists, bool safeModeFileExists, bool environmentSet);

// Three failures within 60 seconds use up a module's budget, and it is
// suspended for the session.
class FailureBudget {
public:
    explicit FailureBudget(int limit = 3, std::chrono::seconds window = std::chrono::seconds(60))
        : limit_(limit), window_(window) {}

    // Records a failure; true when this one uses up the budget.
    bool Record(TimePoint now);
    int Recent(TimePoint now) const;
    void Reset() { failures_.clear(); }

private:
    int limit_;
    std::chrono::seconds window_;
    std::deque<TimePoint> failures_;
};

} // namespace ipt
