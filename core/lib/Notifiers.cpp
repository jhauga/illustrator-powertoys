#include "lib/Notifiers.h"

namespace ipt {

void NotifierRouter::Subscribe(const std::string& name, const std::string& owner, Handler handler) {
    if (!handler) return;
    subscribers_[name].push_back({ owner, std::move(handler) });
}

std::vector<std::string> NotifierRouter::Names() const {
    std::vector<std::string> names;
    for (const auto& [name, list] : subscribers_) {
        (void)list;
        names.push_back(name);
    }
    return names;
}

bool NotifierRouter::Wanted(const std::string& name, const IsActive& isActive) const {
    const auto it = subscribers_.find(name);
    if (it == subscribers_.end()) return false;
    for (const auto& s : it->second) {
        if (!isActive || isActive(s.owner)) return true;
    }
    return false;
}

size_t NotifierRouter::Dispatch(const Notice& notice, const IsActive& isActive, const Invoke& invoke, const Personalize& personalize) const {
    const auto it = subscribers_.find(notice.name);
    if (it == subscribers_.end()) return 0;
    const std::vector<Subscriber> list = it->second; // a handler may not change the list under us
    size_t called = 0;
    for (const auto& s : list) {
        if (isActive && !isActive(s.owner)) continue;
        ++called;
        Notice own = notice;
        if (personalize) personalize(s.owner, own);
        if (invoke) invoke(s.owner, [&] { s.handler(own); });
        else s.handler(own);
    }
    return called;
}

} // namespace ipt
