// Methods and events between the core and the UI. Methods are an allowlist:
// each is named "<module-id>.<name>", and its params are checked against a
// declared shape before the handler runs.
#pragma once

#include <ipt/Json.h>

#include <functional>
#include <stdexcept>
#include <string>
#include <utility>

namespace ipt {

// Thrown by a handler to answer with an error instead of a result.
class MethodError : public std::runtime_error {
public:
    MethodError(std::string code, const std::string& message, std::string path = {}, Json details = nullptr)
        : std::runtime_error(message), code_(std::move(code)), path_(std::move(path)), details_(std::move(details)) {}
    const std::string& Code() const { return code_; }
    const std::string& Path() const { return path_; }
    const Json& Details() const { return details_; }

private:
    std::string code_;
    std::string path_;
    Json details_;
};

struct MethodOptions {
    // Large answers (a layer tree, a page of it): the UI sends these over the
    // script transport, which carries a megabyte five times faster than
    // CSXS events. Requests and answers stay under 4 MB either way.
    bool bulk = false;
};

class Bridge {
public:
    using Handler = std::function<Json(const Json& params)>;
    virtual ~Bridge() = default;
    // shape: {"key": "string", "other?": "number"}. Types are string, number,
    // integer, boolean, object, array and any; "?" marks a key optional, and
    // keys not in the shape are refused. Only during Register.
    virtual bool Handle(std::string method, Handler handler, Json shape = Json::object(), MethodOptions options = {}) = 0;
    // topic: "<module-id>.<name>".
    virtual void Emit(std::string topic, Json payload) = 0;
    // Opens a CEP window by its ui.extensions id; once CEP has started if it
    // has not yet. False, with a reason, for an unknown window.
    virtual bool OpenWindow(const std::string& window, std::string* error = nullptr) = 0;
    // Opens PowerToys Settings on a page: a module's id, or "general". A
    // window already open goes there at once.
    virtual bool OpenSettings(const std::string& page, std::string* error = nullptr) = 0;
};

} // namespace ipt
