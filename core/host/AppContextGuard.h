// Pushes an Illustrator app context for code that runs outside a plug-in
// message, such as a CSXS event callback, and pops it on the way out.
#pragma once

#include "AIContext.h"

namespace ipt::host {

class AppContextGuard {
public:
    AppContextGuard(AIAppContextSuite* suite, SPPluginRef self) : suite_(suite) {
        if (suite_ && suite_->PushAppContext(self, &context_) != kNoErr) suite_ = nullptr;
    }
    ~AppContextGuard() {
        if (suite_) suite_->PopAppContext(context_);
    }
    AppContextGuard(const AppContextGuard&) = delete;
    AppContextGuard& operator=(const AppContextGuard&) = delete;

private:
    AIAppContextSuite* suite_;
    AIAppContextHandle context_ = nullptr;
};

} // namespace ipt::host
