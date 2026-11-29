// The bridge's method router and its event queue. Any extension in
// Illustrator can send a request, so every request is untrusted: methods are
// an allowlist, params are checked against each method's shape, and a
// module's methods answer only while the module is on.
#pragma once

#include <ipt/Bridge.h>
#include <ipt/Json.h>

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace ipt {

// Checks params against a shape such as {"module":"string","patch?":"object"}.
// Returns false with the offending key in path.
bool CheckShape(const Json& shape, const Json& params, std::string& path, std::string& message);

// "core.hello", "swatch-guard.cleanNow": a lowercase owner id, a dot, a name.
bool IsMethodName(std::string_view name);

class Router {
public:
    using Handler = Bridge::Handler;
    // Runs a handler on behalf of its owner; the host counts a module's
    // exceptions against its failure budget here. Rethrows.
    using Invoker = std::function<Json(const std::string& owner, const std::function<Json()>& call)>;

    // False when the name is malformed, taken, or not under the owner's id.
    // bulk marks a method the UI sends over the script transport.
    bool Add(const std::string& owner, std::string method, Handler handler, Json shape = Json::object(), bool bulk = false);
    bool Has(std::string_view method) const;
    // The names of every bulk method, for core.hello.
    std::vector<std::string> BulkMethods() const;

    void SetOwnerActive(std::function<bool(const std::string& owner)> isActive) { isActive_ = std::move(isActive); }
    void SetInvoker(Invoker invoker) { invoker_ = std::move(invoker); }

    // The whole request path: envelope, allowlist, shape, call, response.
    std::string Handle(std::string_view text);

private:
    struct Method {
        std::string owner;
        Handler handler;
        Json shape;
        bool bulk = false;
    };
    std::map<std::string, Method, std::less<>> methods_;
    std::function<bool(const std::string&)> isActive_;
    Invoker invoker_;
};

// Push events kept for the script transport's core.poll, newest last.
class EventQueue {
public:
    explicit EventQueue(size_t capacity = 500) : capacity_(capacity) {}
    // Called with each event's envelope as it is pushed (the CSXS transport).
    void SetListener(std::function<void(const Json& envelope)> listener) { listener_ = std::move(listener); }
    std::uint64_t Push(const std::string& topic, Json payload);
    // Events after the given sequence number, and the newest number.
    Json Since(std::uint64_t after) const;
    std::uint64_t Last() const { return next_ - 1; }

private:
    struct Event {
        std::uint64_t seq;
        Json envelope;
    };
    size_t capacity_;
    std::function<void(const Json&)> listener_;
    std::deque<Event> events_;
    std::uint64_t next_ = 1;
};

} // namespace ipt
