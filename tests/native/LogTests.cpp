#include <catch2/catch_test_macros.hpp>

#include "lib/Files.h"
#include "lib/Log.h"
#include "lib/Paths.h"

#include "TempDir.h"

using namespace ipt;

TEST_CASE("log lines carry the time, level and module", "[log]") {
    CHECK(FormatLogLine("2026-11-28T03:50:12.345", LogLevel::Info, "swatch-guard", "removed 2 swatches") ==
          "2026-11-28T03:50:12.345 info swatch-guard removed 2 swatches\n");
    CHECK(FormatLogLine("t", LogLevel::Warn, "", "two\nlines") == "t warn core two lines\n");
    CHECK(LogFileName("2026-11-28") == "ipt-2026-11-28.log");
    CHECK(ParseLogLevel("debug") == LogLevel::Debug);
    CHECK_FALSE(ParseLogLevel("loud").has_value());
}

TEST_CASE("the level filters what is written", "[log]") {
    TempDir dir;
    Log log({ dir.Path(), 7, 5 * 1024 * 1024, [] { return LogTime{ "2026-11-28", "2026-11-28T10:00:00.000" }; } });
    log.Write(LogLevel::Debug, "core", "hidden");
    log.Write(LogLevel::Info, "core", "shown");
    log.SetLevel(LogLevel::Debug);
    log.Write(LogLevel::Debug, "core", "now shown");
    const auto text = files::Read(dir.File("ipt-2026-11-28.log"));
    REQUIRE(text);
    CHECK(text->find("hidden") == std::string::npos);
    CHECK(text->find("info core shown") != std::string::npos);
    CHECK(text->find("debug core now shown") != std::string::npos);
}

TEST_CASE("a day's file stops at the size cap with one notice", "[log]") {
    TempDir dir;
    Log log({ dir.Path(), 7, 200, [] { return LogTime{ "2026-11-28", "2026-11-28T10:00:00.000" }; } });
    for (int i = 0; i < 20; ++i) log.Write(LogLevel::Info, "core", "a line that takes up some room");
    const auto size = files::Size(dir.File("ipt-2026-11-28.log"));
    REQUIRE(size);
    CHECK(*size <= 200 + 120);
    const auto text = files::Read(dir.File("ipt-2026-11-28.log"));
    CHECK(text->find("log size limit reached") != std::string::npos);
}

TEST_CASE("files older than seven days are pruned", "[log]") {
    const std::vector<std::string> names = { "ipt-2026-11-28.log", "ipt-2026-11-22.log", "ipt-2026-11-21.log",
                                             "ipt-2026-10-01.log", "settings.json",      "ipt-notadate.log" };
    CHECK(LogFilesToPrune(names, "2026-11-28", 7) == std::vector<std::string>{ "ipt-2026-11-21.log", "ipt-2026-10-01.log" });
    // Across a month and a year end.
    CHECK(LogFilesToPrune({ "ipt-2026-12-26.log", "ipt-2026-12-27.log" }, "2027-01-02", 7) ==
          std::vector<std::string>{ "ipt-2026-12-26.log" });

    TempDir dir;
    for (const char* n : { "ipt-2026-11-28.log", "ipt-2026-11-01.log" }) REQUIRE(files::Append(dir.File(n), "x\n"));
    Log log({ dir.Path(), 7, 1024, [] { return LogTime{ "2026-11-28", "t" }; } });
    log.Prune();
    CHECK(files::Exists(dir.File("ipt-2026-11-28.log")));
    CHECK_FALSE(files::Exists(dir.File("ipt-2026-11-01.log")));
}

TEST_CASE("core paths and path tokens", "[paths]") {
    CorePaths paths{ "S", "L", "D" };
    CHECK(paths.SettingsFile() == files::Join("S", "settings.json"));
    CHECK(paths.SentinelFile() == files::Join("S", "startup.sentinel"));
    CHECK(paths.SafeModeFile() == files::Join("S", "safe-mode"));
    CHECK(paths.DefaultSnapshotsDir() == files::Join(files::Join("D", "Illustrator PowerToys"), "Snapshots"));
#ifdef _WIN32
    CHECK(ExpandPathTokens("{documents}/Illustrator PowerToys/Snapshots", paths) == "D\\Illustrator PowerToys\\Snapshots");
#else
    CHECK(ExpandPathTokens("{documents}/Illustrator PowerToys/Snapshots", paths) == "D/Illustrator PowerToys/Snapshots");
#endif
    CHECK(ExpandPathTokens("no tokens", paths) == "no tokens");
}
