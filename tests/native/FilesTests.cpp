#include <catch2/catch_test_macros.hpp>

#include "lib/Files.h"

#include "TempDir.h"

#include <algorithm>

using namespace ipt;

TEST_CASE("folder entries carry sizes and file times", "[files]") {
    TempDir dir;
    REQUIRE(files::WriteAtomic(dir.File("a.ai"), "12345"));
    REQUIRE(files::CreateDirectories(dir.File("sub")));
    auto entries = files::ListEntries(dir.Path());
    std::sort(entries.begin(), entries.end(), [](const auto& x, const auto& y) { return x.name < y.name; });
    REQUIRE(entries.size() == 2);
    CHECK(entries[0].name == "a.ai");
    CHECK_FALSE(entries[0].directory);
    CHECK(entries[0].size == 5);
    CHECK(entries[0].modified == *files::ModifiedStamp(dir.File("a.ai")));
    CHECK(entries[1].name == "sub");
    CHECK(entries[1].directory);
    CHECK(files::ListEntries(dir.File("missing")).empty());
}

TEST_CASE("free space is known for a folder not made yet", "[files]") {
    TempDir dir;
    const auto here = files::FreeSpace(dir.Path());
    REQUIRE(here.has_value());
    CHECK(*here > 0);
    const auto later = files::FreeSpace(files::Join(files::Join(dir.Path(), "not"), "yet"));
    REQUIRE(later.has_value());
    CHECK(*later > 0);
}

TEST_CASE("paths past the classic Windows limit still work", "[files]") {
    TempDir dir;
    // Nested folders of 50 characters each, to well past 260.
    std::vector<std::string> levels;
    std::string deep = dir.Path();
    for (int i = 0; i < 6; ++i) {
        deep = files::Join(deep, std::string(48, static_cast<char>('a' + i)) + "-" + std::to_string(i));
        levels.push_back(deep);
    }
    REQUIRE(deep.size() > 300);
    REQUIRE(files::CreateDirectories(deep));
    const std::string file = files::Join(deep, "Logo--2026-11-28_14-05-33.ai");
    REQUIRE(files::WriteAtomic(file, "snapshot"));
    CHECK(files::Exists(file));
    CHECK(files::Size(file) == 8u);
    CHECK(files::ListEntries(deep).size() == 1);
    const std::string moved = files::Join(deep, "Logo--2026-11-28_14-05-34.ai");
    CHECK(files::Rename(file, moved));
    CHECK(files::Remove(moved));
    CHECK_FALSE(files::Exists(moved));
    for (auto it = levels.rbegin(); it != levels.rend(); ++it) CHECK(files::Remove(*it));
}
