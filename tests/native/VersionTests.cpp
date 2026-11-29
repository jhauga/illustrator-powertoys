#include <catch2/catch_test_macros.hpp>

#include "lib/Version.h"

using namespace ipt;

namespace {
Version V(const char* text) {
    const auto v = Version::Parse(text);
    REQUIRE(v.has_value());
    return *v;
}
} // namespace

TEST_CASE("versions parse and print back", "[version]") {
    for (const char* text : { "0.0.0", "1.0.0", "12.3.40", "1.0.0-alpha.0.0.0", "1.0.0-beta.2.10.3", "2.0.0-rc.0.0.1" }) {
        CHECK(V(text).ToString() == text);
    }
    for (const char* text : { "1.0", "1.0.0.0", "01.0.0", "1.0.0-alpha", "1.0.0-dev.0.0.0", "1.0.0-alpha.01.0.0",
                              "v1.0.0", " 1.0.0", "1.0.0+build.1" }) {
        CHECK_FALSE(Version::Parse(text).has_value());
    }
}

TEST_CASE("precedence follows semver across stages", "[version]") {
    const char* ordered[] = { "1.0.0-alpha.0.0.0", "1.0.0-alpha.0.0.1", "1.0.0-alpha.0.1.0", "1.0.0-alpha.0.10.0",
                              "1.0.0-alpha.1.0.0", "1.0.0-beta.0.0.0",  "1.0.0-rc.0.0.0",    "1.0.0-rc.0.1.0",
                              "1.0.0",             "1.0.1",             "1.1.0-alpha.0.0.0", "2.0.0-alpha.0.0.0" };
    for (size_t i = 0; i + 1 < std::size(ordered); ++i) {
        CHECK(Compare(V(ordered[i]), V(ordered[i + 1])) < 0);
        CHECK(Compare(V(ordered[i + 1]), V(ordered[i])) > 0);
    }
    CHECK(Compare(V("1.0.0-beta.1.2.3"), V("1.0.0-beta.1.2.3")) == 0);
}

TEST_CASE("every bump rule", "[version]") {
    CHECK(ApplyBump(V("1.0.0-alpha.0.0.0"), Bump::C)->ToString() == "1.0.0-alpha.0.0.1");
    CHECK(ApplyBump(V("1.0.0-alpha.0.0.3"), Bump::B)->ToString() == "1.0.0-alpha.0.1.0");
    CHECK(ApplyBump(V("1.0.0-alpha.0.4.2"), Bump::A)->ToString() == "1.0.0-alpha.1.0.0");
    CHECK(ApplyBump(V("1.0.0"), Bump::C)->ToString() == "1.0.1");
    CHECK(ApplyBump(V("1.0.3"), Bump::B)->ToString() == "1.1.0");
    CHECK(ApplyBump(V("1.4.2"), Bump::A)->ToString() == "2.0.0");
    CHECK(ApplyBump(V("1.0.0-rc.0.1.0"), Bump::Release)->ToString() == "1.0.0");
    CHECK_FALSE(ApplyBump(V("1.0.0-beta.0.1.0"), Bump::Release).has_value());

    CHECK(ApplyStage(V("1.0.0-alpha.2.3.1"), "beta")->ToString() == "1.0.0-beta.0.0.0");
    CHECK(ApplyStage(V("1.0.0-beta.0.5.0"), "rc")->ToString() == "1.0.0-rc.0.0.0");
    CHECK_FALSE(ApplyStage(V("1.0.0-rc.0.0.0"), "beta").has_value());
    CHECK_FALSE(ApplyStage(V("1.0.0-beta.0.0.0"), "beta").has_value());
    CHECK_FALSE(ApplyStage(V("1.0.0"), "beta").has_value());
    CHECK_FALSE(ApplyStage(V("1.0.0-alpha.0.0.0"), "alpha").has_value());

    CHECK(ApplyTarget(V("1.0.0"), "1.1.0")->ToString() == "1.1.0-alpha.0.0.0");
    CHECK(ApplyTarget(V("1.0.0-beta.0.2.0"), "2.0.0")->ToString() == "2.0.0-alpha.0.0.0");
    CHECK_FALSE(ApplyTarget(V("1.0.0"), "1.0.0").has_value());
    CHECK_FALSE(ApplyTarget(V("1.0.0"), "1.1.0-alpha.0.0.0").has_value());
}

TEST_CASE("numeric fields carry the target for every pre-release", "[version]") {
    CHECK(V("1.0.0-alpha.0.1.0").Target() == "1.0.0");
    CHECK(V("1.0.0-alpha.0.1.0").Numeric4() == "1.0.0.0");
    CHECK(V("1.2.3").Numeric4() == "1.2.3.0");
    CHECK(V("1.0.0-beta.3.0.0").IsPrerelease());
    CHECK_FALSE(V("1.0.0").IsPrerelease());
}

TEST_CASE("host versions and tested-host patterns", "[version]") {
    const auto host = HostVersion::Parse("30.8.2");
    REQUIRE(host);
    CHECK(host->ToString() == "30.8.2");
    CHECK(HostVersion::Parse("31.0")->ToString() == "31.0.0");
    CHECK_FALSE(HostVersion::Parse("thirty").has_value());

    CHECK(HostMatches("30.x", *host));
    CHECK(HostMatches("30", *host));
    CHECK(HostMatches("30.8.x", *host));
    CHECK(HostMatches("30.8.2", *host));
    CHECK_FALSE(HostMatches("30.7.x", *host));
    CHECK_FALSE(HostMatches("31.x", *host));
    CHECK_FALSE(HostMatches("30.x.2", *host));
    CHECK(HostIsTested({ "29.x", "30.x" }, *host));
    CHECK_FALSE(HostIsTested({ "31.x" }, *host));
    CHECK_FALSE(HostIsTested({}, *host));
}
