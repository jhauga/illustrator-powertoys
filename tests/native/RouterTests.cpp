#include <catch2/catch_test_macros.hpp>

#include "lib/Envelope.h"
#include "lib/Router.h"

#include <stdexcept>

using namespace ipt;

namespace {

Json Call(Router& router, const std::string& text) { return Json::parse(router.Handle(text)); }

std::string Req(const char* method, Json params = Json::object(), Json id = "c-1") {
    return Json{ { "v", 1 }, { "kind", "request" }, { "id", id }, { "client", "settings" }, { "method", method },
                 { "params", params } }
        .dump();
}

} // namespace

TEST_CASE("malformed input is refused with a code", "[router]") {
    Router router;
    CHECK(Call(router, "not json")["error"]["code"] == "malformed");
    CHECK(Call(router, "[1,2]")["error"]["code"] == "malformed");
    CHECK(Call(router, R"({"v":2,"kind":"request","id":"a","method":"core.hello"})")["error"]["code"] == "unsupportedVersion");
    CHECK(Call(router, R"({"v":1,"kind":"response","id":"a","method":"core.hello"})")["error"]["code"] == "malformed");
    CHECK(Call(router, R"({"v":1,"kind":"request","id":"a"})")["error"]["code"] == "malformed");
    CHECK(Call(router, R"({"v":1,"kind":"request","id":"a","method":"core.hello","params":[1]})")["error"]["code"] == "invalid");
    CHECK(Call(router, std::string(kMaxRequestBytes + 1, ' '))["error"]["code"] == "invalid");
}

TEST_CASE("a request over the limit is refused to the window that sent it", "[router]") {
    Router router;
    router.Add("core", "core.hello", [](const Json&) { return Json::object(); });
    const auto big = [](const std::string& head) {
        return head + R"(,"method":"core.hello","params":{"payload":")" + std::string(kMaxRequestBytes, 'x') + R"("}})";
    };
    const Json named = Call(router, big(R"({"v":1,"kind":"request","id":"settings-ab-7","client":"settings")"));
    CHECK(named["ok"] == false);
    CHECK(named["error"]["code"] == "invalid");
    CHECK(named["id"] == "settings-ab-7");
    CHECK(named["client"] == "settings");

    const Json numbered = Call(router, big(R"({"v":1,"kind":"request","id":42,"client":"layers")"));
    CHECK(numbered["id"] == 42);
    CHECK(numbered["client"] == "layers");

    const Json escaped = Call(router, big(R"({"v":1,"kind":"request","id":"a\"b","client":"x y")"));
    CHECK(escaped["id"] == "a\"b");
    CHECK(escaped["client"] == ""); // only plain window names are echoed
}

TEST_CASE("bulk methods are listed", "[router]") {
    Router router;
    router.Add("core", "core.hello", [](const Json&) { return Json::object(); });
    router.Add("layers", "layers.page", [](const Json&) { return Json::object(); }, Json::object(), true);
    router.Add("layers", "layers.delta", [](const Json&) { return Json::object(); });
    CHECK(router.BulkMethods() == std::vector<std::string>{ "layers.page" });
}

TEST_CASE("ids and clients are echoed, even on errors", "[router]") {
    Router router;
    router.Add("core", "core.hello", [](const Json&) { return Json{ { "protocol", 1 } }; });
    const Json ok = Call(router, Req("core.hello", Json::object(), 42));
    CHECK(ok["v"] == 1);
    CHECK(ok["kind"] == "response");
    CHECK(ok["id"] == 42);
    CHECK(ok["client"] == "settings");
    CHECK(ok["ok"] == true);
    CHECK(ok["result"]["protocol"] == 1);
    const Json bad = Call(router, R"({"v":2,"id":"x7","client":"palette"})");
    CHECK(bad["id"] == "x7");
    CHECK(bad["client"] == "palette");
    CHECK(Call(router, R"({"v":1,"kind":"request","id":{"no":1},"method":"core.hello"})")["id"].is_null());
}

TEST_CASE("only listed methods answer", "[router]") {
    Router router;
    CHECK(Call(router, Req("core.nothing"))["error"]["code"] == "unknownMethod");
    CHECK_FALSE(router.Add("core", "Core.Bad", [](const Json&) { return Json(); }));
    CHECK_FALSE(router.Add("core", "nodot", [](const Json&) { return Json(); }));
    CHECK_FALSE(router.Add("swatch-guard", "core.steal", [](const Json&) { return Json(); })); // not its prefix
    CHECK(router.Add("swatch-guard", "swatch-guard.cleanNow", [](const Json&) { return Json(); }));
    CHECK_FALSE(router.Add("swatch-guard", "swatch-guard.cleanNow", [](const Json&) { return Json(); })); // taken
}

TEST_CASE("params are checked against the method's shape", "[router]") {
    Router router;
    router.Add("core", "core.setSettings", [](const Json& p) { return p; },
               Json{ { "module", "string" }, { "patch", "object" }, { "dryRun?", "boolean" } });
    CHECK(Call(router, Req("core.setSettings", Json{ { "module", "a" }, { "patch", Json::object() } }))["ok"] == true);
    const Json missing = Call(router, Req("core.setSettings", Json{ { "module", "a" } }));
    CHECK(missing["error"]["code"] == "invalid");
    CHECK(missing["error"]["path"] == "patch");
    CHECK(Call(router, Req("core.setSettings", Json{ { "module", 1 }, { "patch", Json::object() } }))["error"]["path"] == "module");
    CHECK(Call(router, Req("core.setSettings", Json{ { "module", "a" }, { "patch", Json::object() }, { "path", "C:\\x" } }))
              ["error"]["path"] == "path");
    CHECK(Call(router, Req("core.setSettings",
                           Json{ { "module", "a" }, { "patch", Json::object() }, { "dryRun", "yes" } }))["error"]["code"] == "invalid");
}

TEST_CASE("handler errors become error responses", "[router]") {
    Router router;
    router.Add("core", "core.fail", [](const Json&) -> Json { throw MethodError("invalid", "multiplier must be between 1 and 5", "multiplier"); });
    router.Add("core", "core.crash", [](const Json&) -> Json { throw std::runtime_error("boom"); });
    const Json fail = Call(router, Req("core.fail"));
    CHECK(fail["ok"] == false);
    CHECK(fail["error"]["code"] == "invalid");
    CHECK(fail["error"]["message"] == "multiplier must be between 1 and 5");
    CHECK(fail["error"]["path"] == "multiplier");
    const Json crash = Call(router, Req("core.crash"));
    CHECK(crash["error"]["code"] == "internal");
    CHECK(crash["error"]["message"].get<std::string>().find("boom") == std::string::npos); // details stay in the log
}

TEST_CASE("a module's methods answer only while it is on", "[router]") {
    Router router;
    bool on = false;
    router.SetOwnerActive([&](const std::string& owner) { return owner == "template" && on; });
    router.Add("template", "template.runCount", [](const Json&) { return Json{ { "runCount", 3 } }; });
    CHECK(Call(router, Req("template.runCount"))["error"]["code"] == "moduleOff");
    on = true;
    CHECK(Call(router, Req("template.runCount"))["result"]["runCount"] == 3);
}

TEST_CASE("the invoker sees every call with its owner", "[router]") {
    Router router;
    std::vector<std::string> owners;
    router.SetInvoker([&](const std::string& owner, const std::function<Json()>& call) {
        owners.push_back(owner);
        return call();
    });
    router.Add("core", "core.a", [](const Json&) { return Json(1); });
    Call(router, Req("core.a"));
    CHECK(owners == std::vector<std::string>{ "core" });
}

TEST_CASE("events queue for polling, oldest dropped first", "[router]") {
    EventQueue queue(3);
    for (int i = 1; i <= 5; ++i) queue.Push("core.settingsChanged", Json{ { "n", i } });
    const Json all = queue.Since(0);
    REQUIRE(all["events"].size() == 3);
    CHECK(all["events"][0]["payload"]["n"] == 3);
    CHECK(all["events"][0]["kind"] == "event");
    CHECK(all["events"][0]["topic"] == "core.settingsChanged");
    CHECK(all["last"] == 5);
    CHECK(queue.Since(4)["events"].size() == 1);
    CHECK(queue.Since(5)["events"].empty());
}
