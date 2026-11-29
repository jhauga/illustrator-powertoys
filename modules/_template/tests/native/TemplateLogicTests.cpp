#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/TemplateLogic.h"

using ipt::template_module::BuildGreeting;

TEST_CASE("template greeting names the document and the run", "[template]") {
    CHECK(BuildGreeting("Hello", "Untitled-1.ai", 3, true) == "Hello, Untitled-1.ai (run 3)");
}

TEST_CASE("template greeting leaves the count out when asked", "[template]") {
    CHECK(BuildGreeting("Hi", "Untitled-1.ai", 3, false) == "Hi, Untitled-1.ai");
}

TEST_CASE("template greeting falls back for empty values", "[template]") {
    CHECK(BuildGreeting("", "", 0, true) == "Hello, no document");
}
