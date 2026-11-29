#include <catch2/catch_test_macros.hpp>

#include "../../native/logic/Snapshots.h"

using namespace ipt::snapshot_saver;

TEST_CASE("snapshot names", "[snapshot-saver]") {
    const Stamp s{ 2026, 11, 28, 14, 5, 33 };
    CHECK(FileName("Logo", s) == "Logo--2026-11-28_14-05-33.ai");
    CHECK(FileName("Logo", s, 2) == "Logo--2026-11-28_14-05-33-2.ai");
    CHECK(FolderName("Logo", "1a2b3c4d") == "Logo--1a2b3c4d");
    CHECK(StemOf("Logo.ai") == "Logo");
    CHECK(StemOf("Untitled-1") == "Untitled-1");
    CHECK(StemOf("C:\\Art\\Poster.v2.ai") == "Poster.v2");
    CHECK(StemOf(".hidden") == ".hidden");
}

TEST_CASE("stems are safe on both systems", "[snapshot-saver]") {
    CHECK(SanitizeStem("Logo") == "Logo");
    CHECK(SanitizeStem("a<b>c:d\"e/f\\g|h?i*j") == "a_b_c_d_e_f_g_h_i_j");
    CHECK(SanitizeStem("tab\there") == "tab_here");
    CHECK(SanitizeStem("ends with dots...") == "ends with dots");
    CHECK(SanitizeStem("  spaced  ") == "spaced");
    CHECK(SanitizeStem("") == "Untitled");
    CHECK(SanitizeStem("...") == "Untitled");
    CHECK(SanitizeStem("CON") == "CON_");
    CHECK(SanitizeStem("com3") == "com3_");
    CHECK(SanitizeStem("nul.backup") == "nul.backup_");
    CHECK(SanitizeStem("CONSOLE") == "CONSOLE");
    CHECK(SanitizeStem("LPT0") == "LPT0");

    const std::string longName(100, 'x');
    CHECK(SanitizeStem(longName).size() == 80);
    // 79 ASCII bytes then a two-byte character: it is dropped whole, not cut.
    const std::string accented = std::string(79, 'a') + "\xC3\xA9" + "z";
    const std::string kept = SanitizeStem(accented);
    CHECK(kept == std::string(79, 'a'));
}

TEST_CASE("the path key folds case and separators", "[snapshot-saver]") {
    CHECK(PathKey("C:\\Art\\Logo.ai") == PathKey("c:/art/logo.ai"));
    CHECK(PathKey("C:\\Art\\Logo.ai") != PathKey("C:\\Other\\Logo.ai"));
    CHECK(PathKey("x").size() == 8);
    CHECK(PathKey("") == "811c9dc5"); // FNV-1a's offset basis
    CHECK(SessionKey(1) != SessionKey(2));
    CHECK(SessionKey(42).size() == 8);
    CHECK(SessionKey(42) == SessionKey(42));
}

TEST_CASE("which names are snapshots", "[snapshot-saver]") {
    CHECK(IsSnapshotOf("Logo--2026-11-28_14-05-33.ai", "Logo"));
    CHECK(IsSnapshotOf("Logo--2026-11-28_14-05-33-2.ai", "Logo"));
    CHECK(IsSnapshotOf("Logo--2026-11-28_14-05-33.AI", "Logo"));
    CHECK_FALSE(IsSnapshotOf("Logo--2026-11-28_14-05-33.ai", "Logo2"));
    CHECK_FALSE(IsSnapshotOf("Logo2--2026-11-28_14-05-33.ai", "Logo"));
    CHECK_FALSE(IsSnapshotOf("Logo--2026-11-28.ai", "Logo"));
    CHECK_FALSE(IsSnapshotOf("Logo--2026-11-28_14-05-33-.ai", "Logo"));
    CHECK_FALSE(IsSnapshotOf("Logo--2026-11-28_14-05-33-x.ai", "Logo"));
    CHECK_FALSE(IsSnapshotOf("Logo--2026-11-28_14-05-33.pdf", "Logo"));
    CHECK_FALSE(IsSnapshotOf("notes.txt", "Logo"));
    CHECK(IsSnapshotOf("A--b--2026-11-28_14-05-33.ai", "A--b")); // a stem with -- of its own
}

TEST_CASE("pruning: only snapshots, oldest first", "[snapshot-saver]") {
    const std::vector<FileInfo> files = {
        { "Logo--2026-11-28_14-05-33.ai", 300 },
        { "Logo--2026-11-28_14-00-00.ai", 100 },
        { "notes.txt", 1 },                           // never touched
        { "Logo--2026-11-28_14-10-00.ai", 200 },      // older by file time than its name says
        { "Other--2026-11-28_13-00-00.ai", 5 },       // another stem
        { "Logo--2026-11-28_14-20-00-2.ai", 400 },
    };
    CHECK(ToPrune(files, "Logo", 2) ==
          std::vector<std::string>{ "Logo--2026-11-28_14-00-00.ai", "Logo--2026-11-28_14-10-00.ai" });
    CHECK(ToPrune(files, "Logo", 4).empty());
    CHECK(ToPrune(files, "Logo", 0).size() == 3); // at least one is always kept
    CHECK(ToPrune({}, "Logo", 1).empty());
}

TEST_CASE("when a snapshot is due", "[snapshot-saver]") {
    Inputs in;
    in.changed = true;
    in.modified = true;
    in.secondsSinceBase = 600;
    in.secondsSinceEdit = 10;
    in.lastSizeBytes = 10ull * 1024 * 1024;
    in.freeBytes = 50ull * 1024 * 1024 * 1024;
    CHECK(Decide(in) == Decision::Write);

    Inputs c = in;
    c.changed = false;
    CHECK(Decide(c) == Decision::NotChanged);
    c = in;
    c.modified = false;
    CHECK(Decide(c) == Decision::NotModified);
    c = in;
    c.untitled = true;
    CHECK(Decide(c) == Decision::Write);
    c.includeUnsaved = false;
    CHECK(Decide(c) == Decision::Untitled);
    c = in;
    c.insideSnapshotFolder = true;
    CHECK(Decide(c) == Decision::InSnapshotFolder);
    c = in;
    c.secondsSinceBase = 599;
    CHECK(Decide(c) == Decision::Waiting);
    c = in;
    c.secondsSinceEdit = 4;
    CHECK(Decide(c) == Decision::Busy);
    c.idleSeconds = 0;
    CHECK(Decide(c) == Decision::Write);
    c = in;
    c.lastSizeBytes = 501ull * 1024 * 1024;
    CHECK(Decide(c) == Decision::TooLarge);
    c.skipLargerThanMB = 0; // no limit
    CHECK(Decide(c) == Decision::Write);
    c = in;
    c.lastSizeBytes.reset(); // the first snapshot: no size known yet
    CHECK(Decide(c) == Decision::Write);
    c = in;
    c.freeBytes = 1023ull * 1024 * 1024;
    CHECK(Decide(c) == Decision::DiskFull);
    c.freeBytes.reset(); // unknown: not a reason to stop
    CHECK(Decide(c) == Decision::Write);
    CHECK(std::string(Describe(Decision::Busy)) == "still being edited");
}
