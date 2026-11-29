#include "lib/Safety.h"

namespace ipt {

const char* ToString(SafeModeReason reason) {
    switch (reason) {
    case SafeModeReason::None: return "none";
    case SafeModeReason::Crash: return "crash";
    case SafeModeReason::File: return "file";
    case SafeModeReason::Environment: return "environment";
    }
    return "none";
}

SafeModeReason DecideSafeMode(bool sentinelExists, bool safeModeFileExists, bool environmentSet) {
    if (environmentSet) return SafeModeReason::Environment;
    if (safeModeFileExists) return SafeModeReason::File;
    if (sentinelExists) return SafeModeReason::Crash;
    return SafeModeReason::None;
}

bool FailureBudget::Record(TimePoint now) {
    failures_.push_back(now);
    while (!failures_.empty() && now - failures_.front() >= window_) failures_.pop_front();
    return static_cast<int>(failures_.size()) >= limit_;
}

int FailureBudget::Recent(TimePoint now) const {
    int n = 0;
    for (const auto& t : failures_) {
        if (now - t < window_) ++n;
    }
    return n;
}

} // namespace ipt
