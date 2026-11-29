#include "lib/Envelope.h"

#include <regex>

namespace ipt {
namespace {

// The id and client of a request too large to parse, from its first bytes:
// the UI's client writes v, kind, id and client before the params, so a
// refusal can still be addressed to the window that sent it.
void PeekAddress(std::string_view text, Json& id, std::string& client) {
    const std::string head(text.substr(0, 1024));
    static const std::regex idString(R"re("id"\s*:\s*"((?:[^"\\]|\\.){0,128})")re");
    static const std::regex idNumber(R"re("id"\s*:\s*(-?\d{1,15})[,}\s])re");
    static const std::regex clientString(R"re("client"\s*:\s*"([A-Za-z0-9._-]{0,64})")re");
    std::smatch m;
    if (std::regex_search(head, m, idString)) {
        const Json parsed = Json::parse("\"" + m[1].str() + "\"", nullptr, false);
        if (parsed.is_string()) id = parsed;
    } else if (std::regex_search(head, m, idNumber)) {
        id = std::stoll(m[1].str());
    }
    if (std::regex_search(head, m, clientString)) client = m[1].str();
}

} // namespace

std::optional<Request> ParseRequest(std::string_view text, EnvelopeError& error, Json& id, std::string& client) {
    id = nullptr;
    client.clear();
    if (text.size() > kMaxRequestBytes) {
        PeekAddress(text, id, client);
        error = { "invalid", "The request is larger than 4 MB; large data goes in pages." };
        return std::nullopt;
    }
    const Json doc = Json::parse(text.begin(), text.end(), nullptr, false);
    if (doc.is_discarded() || !doc.is_object()) {
        error = { "malformed", "The request is not a JSON object." };
        return std::nullopt;
    }
    if (const auto it = doc.find("id"); it != doc.end() && (it->is_string() || it->is_number_integer())) id = *it;
    if (const auto it = doc.find("client"); it != doc.end() && it->is_string()) client = it->get<std::string>().substr(0, 64);

    const auto v = doc.find("v");
    if (v == doc.end() || !v->is_number_integer() || v->get<long long>() != kProtocolVersion) {
        error = { "unsupportedVersion", "This core speaks protocol version 1." };
        return std::nullopt;
    }
    const auto kind = doc.find("kind");
    const auto method = doc.find("method");
    if (kind == doc.end() || *kind != "request" || method == doc.end() || !method->is_string() ||
        method->get<std::string>().empty() || method->get<std::string>().size() > 128) {
        error = { "malformed", "A request needs kind \"request\" and a method name." };
        return std::nullopt;
    }
    Request request;
    request.id = id;
    request.client = client;
    request.method = method->get<std::string>();
    if (const auto params = doc.find("params"); params != doc.end() && !params->is_null()) {
        if (!params->is_object()) {
            error = { "invalid", "params must be an object." };
            return std::nullopt;
        }
        request.params = *params;
    }
    return request;
}

namespace {
Json Base(const Json& id, const std::string& client) {
    return Json{ { "v", kProtocolVersion }, { "kind", "response" }, { "id", id }, { "client", client } };
}
} // namespace

std::string OkResponse(const Json& id, const std::string& client, Json result) {
    Json r = Base(id, client);
    r["ok"] = true;
    r["result"] = std::move(result);
    return r.dump();
}

std::string ErrorResponse(const Json& id, const std::string& client, const std::string& code,
                          const std::string& message, const std::string& path, const Json& details) {
    Json r = Base(id, client);
    r["ok"] = false;
    Json error{ { "code", code }, { "message", message } };
    if (!path.empty()) error["path"] = path;
    if (!details.is_null()) error["details"] = details;
    r["error"] = std::move(error);
    return r.dump();
}

Json EventEnvelope(const std::string& topic, Json payload) {
    return Json{ { "v", kProtocolVersion }, { "kind", "event" }, { "topic", topic }, { "payload", std::move(payload) } };
}

} // namespace ipt
