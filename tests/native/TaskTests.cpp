#include <catch2/catch_test_macros.hpp>

#include "lib/Debounce.h"

#include <string>
#include <vector>

using namespace ipt;
using namespace std::chrono_literals;

namespace {
const TimePoint t0 = TimePoint() + 1000s;
const auto noClock = std::function<TimePoint()>();
} // namespace

TEST_CASE("deferred tasks run at the next tick, in order", "[tasks]") {
    TaskScheduler s;
    std::vector<int> ran;
    s.Defer("core", [&] { ran.push_back(1); }, t0);
    s.Defer("core", [&] { ran.push_back(2); }, t0);
    CHECK(s.Pending() == 2);
    CHECK(s.RunDue(t0, 20ms, noClock) == 2);
    CHECK(ran == std::vector<int>{ 1, 2 });
    CHECK_FALSE(s.HasPending());
}

TEST_CASE("After waits for its delay", "[tasks]") {
    TaskScheduler s;
    int ran = 0;
    s.After("core", 10000ms, [&] { ++ran; }, t0);
    s.RunDue(t0 + 9s, 20ms, noClock);
    CHECK(ran == 0);
    s.RunDue(t0 + 10s, 20ms, noClock);
    CHECK(ran == 1);
}

TEST_CASE("debounce coalesces calls with the same key", "[tasks]") {
    TaskScheduler s;
    std::vector<std::string> ran;
    s.Debounce("bottom-cue", "ensure", 100ms, [&] { ran.push_back("first"); }, t0);
    s.Debounce("bottom-cue", "ensure", 100ms, [&] { ran.push_back("second"); }, t0 + 60ms);
    s.Debounce("bottom-cue", "other", 100ms, [&] { ran.push_back("other"); }, t0 + 60ms);
    s.Debounce("swatch-guard", "ensure", 100ms, [&] { ran.push_back("another module"); }, t0 + 60ms);
    CHECK(s.Pending() == 3);
    s.RunDue(t0 + 120ms, 20ms, noClock); // the first call's time has passed, but it was replaced
    CHECK(ran.empty());
    s.RunDue(t0 + 160ms, 20ms, noClock);
    CHECK(ran == std::vector<std::string>{ "second", "other", "another module" });
}

TEST_CASE("Every repeats, and catches up without bursts", "[tasks]") {
    TaskScheduler s;
    int ran = 0;
    s.Every("snapshot-saver", 1000ms, [&] { ++ran; }, t0);
    s.RunDue(t0 + 999ms, 20ms, noClock);
    CHECK(ran == 0);
    s.RunDue(t0 + 1s, 20ms, noClock);
    CHECK(ran == 1);
    s.RunDue(t0 + 10s, 20ms, noClock); // nine periods late: one run, not nine
    CHECK(ran == 2);
    CHECK(*s.NextDue() == t0 + 11s);
}

TEST_CASE("cancelling one task or a whole owner", "[tasks]") {
    TaskScheduler s;
    int a = 0, b = 0;
    const TaskId id = s.Defer("scroll-boost", [&] { ++a; }, t0);
    s.Every("scroll-boost", 100ms, [&] { ++a; }, t0);
    s.Defer("color-copy", [&] { ++b; }, t0);
    CHECK(s.Cancel(id));
    CHECK_FALSE(s.Cancel(id));
    CHECK(s.CancelOwner("scroll-boost") == 1);
    s.RunDue(t0 + 1s, 20ms, noClock);
    CHECK(a == 0);
    CHECK(b == 1);
}

TEST_CASE("a task scheduled while running waits for the next tick", "[tasks]") {
    TaskScheduler s;
    int ran = 0;
    std::function<void()> again = [&] {
        ++ran;
        s.Defer("core", again, t0);
    };
    s.Defer("core", again, t0);
    CHECK(s.RunDue(t0, 20ms, noClock) == 1);
    CHECK(s.RunDue(t0, 20ms, noClock) == 1);
    CHECK(ran == 2);
}

TEST_CASE("the time budget leaves the rest for later", "[tasks]") {
    TaskScheduler s;
    TimePoint now = t0;
    int ran = 0;
    for (int i = 0; i < 5; ++i) s.Defer("core", [&] { ++ran; now += 15ms; }, t0);
    const auto clock = [&] { return now; };
    CHECK(s.RunDue(t0, 20ms, clock) == 2); // 15 ms, then 30 ms: over the 20 ms budget
    CHECK(s.Pending() == 3);
    s.RunDue(t0, 20ms, clock);
    s.RunDue(t0, 20ms, clock);
    CHECK(ran == 5);
}

TEST_CASE("the invoker runs every task with its owner", "[tasks]") {
    TaskScheduler s;
    std::vector<std::string> owners;
    s.SetInvoker([&](const std::string& owner, const TaskScheduler::Fn& fn) {
        owners.push_back(owner);
        fn();
    });
    s.Defer("template", [] {}, t0);
    s.RunDue(t0, 20ms, noClock);
    CHECK(owners == std::vector<std::string>{ "template" });
}
