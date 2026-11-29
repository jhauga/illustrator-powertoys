#include "lib/Router.h"

#include "lib/Envelope.h"

#include <exception>
#include <regex>

namespace ipt {
namespace {

bool TypeMatches(const std::string& type, const Json& value) {
    if (type == "any") return true;
    if (type == "string") return value.is_string();
    if (type == "number") return value.is_number();
    if (type == "integer") return value.is_number_integer();
    if (type == "boolean") return value.is_boolean();
    if (type == "object") return value.is_object();
    if (type == "array") return value.is_array();
    return false;
}

} // namespace

bool CheckShape(const Json& shape, const Json& params, std::string& path, std::string& message) {
    if (!params.is_object()) {
        path.clear();
        message = "params must be an object";
        return false;
    }
    std::map<std::string, std::pair<std::string, bool>> expected; // key -> (type, optional)
    if (shape.is_object()) {
        for (const auto& [key, type] : shape.items()) {
            const bool optional = !key.empty() && key.back() == '?';
            expected[optional ? key.substr(0, key.size() - 1) : key] = { type.is_string() ? type.get<std::string>() : "any",
                                                                         optional };
        }
    }
    for (const auto& [key, value] : params.items()) {
        const auto it = expected.find(key);
        if (it == expected.end()) {
            path = key;
            message = "\"" + key + "\" is not a parameter of this method";
            return false;
        }
        if (!TypeMatches(it->second.first, value)) {
            path = key;
            message = "\"" + key + "\" must be " + it->second.first;
            return false;
        }
    }
    for (const auto& [key, spec] : expected) {
        if (!spec.second && !params.contains(key)) {
            path = key;
            message = "\"" + key + "\" is required";
            return false;
        }
    }
    return true;
}

bool IsMethodName(std::string_view name) {
    static const std::regex form(R"(^[a-z][a-z0-9-]*\.[A-Za-z][A-Za-z0-9.]*$)");
    return name.size() <= 128 && std::regex_match(std::string(name), form);
}

bool Router::Add(const std::string& owner, std::string method, Handler handler, Json shape, bool bulk) {
    if (!IsMethodName(method) || !handler) return false;
    if (method.compare(0, owner.size() + 1, owner + ".") != 0) return false;
    if (methods_.count(method)) return false;
    methods_.emplace(std::move(method), Method{ owner, std::move(handler), std::move(shape), bulk });
    return true;
}

bool Router::Has(std::string_view method) const { return methods_.find(method) != methods_.end(); }

std::vector<std::string> Router::BulkMethods() const {
    std::vector<std::string> names;
    for (const auto& [name, method] : methods_) {
        if (method.bulk) names.push_back(name);
    }
    return names;
}

std::string Router::Handle(std::string_view text) {
    EnvelopeError envelopeError;
    Json id;
    std::string client;
    const auto request = ParseRequest(text, envelopeError, id, client);
    if (!request) return ErrorResponse(id, client, envelopeError.code, envelopeError.message);

    const auto it = methods_.find(request->method);
    if (it == methods_.end()) {
        return ErrorResponse(id, client, "unknownMethod", "Unknown method: " + request->method.substr(0, 64));
    }
    const Method& method = it->second;
    if (method.owner != "core" && method.owner != "test" && isActive_ && !isActive_(method.owner)) {
        return ErrorResponse(id, client, "moduleOff", "The module " + method.owner + " is switched off.");
    }
    std::string path, message;
    if (!CheckShape(method.shape, request->params, path, message)) {
        return ErrorResponse(id, client, "invalid", message, path);
    }

    try {
        const auto call = [&]() { return method.handler(request->params); };
        Json result = invoker_ ? invoker_(method.owner, call) : call();
        return OkResponse(id, client, std::move(result));
    } catch (const MethodError& e) {
        return ErrorResponse(id, client, e.Code(), e.what(), e.Path(), e.Details());
    } catch (const std::exception&) {
        return ErrorResponse(id, client, "internal", "The request failed; the log has the details.");
    } catch (...) {
        return ErrorResponse(id, client, "internal", "The request failed; the log has the details.");
    }
}

std::uint64_t EventQueue::Push(const std::string& topic, Json payload) {
    const std::uint64_t seq = next_++;
    Json envelope = EventEnvelope(topic, std::move(payload));
    envelope["seq"] = seq;
    if (listener_) listener_(envelope);
    events_.push_back({ seq, std::move(envelope) });
    while (events_.size() > capacity_) events_.pop_front();
    return seq;
}

Json EventQueue::Since(std::uint64_t after) const {
    Json list = Json::array();
    for (const auto& e : events_) {
        if (e.seq > after) list.push_back(e.envelope);
    }
    return Json{ { "events", std::move(list) }, { "last", Last() } };
}

} // namespace ipt
