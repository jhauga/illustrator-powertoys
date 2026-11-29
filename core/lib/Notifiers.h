// Fan-out of SDK notifications to module subscribers. The host adds one SDK
// notifier per name; this keeps who listens to which, and calls only
// subscribers whose module is on.
#pragma once

#include <ipt/Notice.h>

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace ipt {

class NotifierRouter {
public:
    using Handler = std::function<void(const Notice&)>;
    using IsActive = std::function<bool(const std::string& owner)>;
    using Invoke = std::function<void(const std::string& owner, const std::function<void()>& call)>;
    // What a notice says differs by subscriber (selfInflicted is its own
    // edits' only): each gets a copy, made right for it.
    using Personalize = std::function<void(const std::string& owner, Notice& notice)>;

    void Subscribe(const std::string& name, const std::string& owner, Handler handler);
    std::vector<std::string> Names() const;
    // True when any subscriber of the name is active, so the SDK notifier is needed.
    bool Wanted(const std::string& name, const IsActive& isActive) const;
    // Returns how many subscribers were called.
    size_t Dispatch(const Notice& notice, const IsActive& isActive, const Invoke& invoke, const Personalize& personalize = {}) const;

private:
    struct Subscriber {
        std::string owner;
        Handler handler;
    };
    std::map<std::string, std::vector<Subscriber>, std::less<>> subscribers_;
};

} // namespace ipt
