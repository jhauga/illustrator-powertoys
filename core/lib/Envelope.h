// Bridge protocol v1 envelopes, the same on every transport:
//   {"v":1,"kind":"request","id":"c7-42","client":"settings","method":"core.hello","params":{}}
//   {"v":1,"kind":"response","id":"c7-42","client":"settings","ok":true,"result":{}}
//   {"v":1,"kind":"event","topic":"core.settingsChanged","payload":{}}
#pragma once

#include <ipt/Json.h>

#include <optional>
#include <string>
#include <string_view>

namespace ipt {

inline constexpr int kProtocolVersion = 1;
inline constexpr size_t kMaxRequestBytes = 4 * 1024 * 1024;

struct Request {
    Json id;            // string, integer or null
    std::string client; // which window sent it; echoed back
    std::string method;
    Json params = Json::object();
};

struct EnvelopeError {
    std::string code;
    std::string message;
};

// Parses a request. On failure, id and client are still filled in when the
// text carried them, so the error can be addressed.
std::optional<Request> ParseRequest(std::string_view text, EnvelopeError& error, Json& id, std::string& client);

std::string OkResponse(const Json& id, const std::string& client, Json result);
std::string ErrorResponse(const Json& id, const std::string& client, const std::string& code,
                          const std::string& message, const std::string& path = {}, const Json& details = nullptr);
Json EventEnvelope(const std::string& topic, Json payload);

} // namespace ipt
