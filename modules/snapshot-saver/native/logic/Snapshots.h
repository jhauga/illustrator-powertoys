// Snapshot Saver's rules without the SDK: names for snapshot folders and
// files, which files pruning may delete, and whether a document is due for
// a snapshot now.
//
//   <folder>/<stem>--<8-hex hash of the full path>/<stem>--2026-11-28_14-05-33.ai
//   <folder>/Untitled-1--<session key>/Untitled-1--2026-11-28_14-05-33.ai
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ipt::snapshot_saver {

struct Stamp {
    int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
};

// A file name without its extension, safe on Windows and macOS: no
// <>:"/\|?* or control characters, no trailing dots or spaces, not a
// Windows device name, at most 80 bytes (never cutting a character).
std::string SanitizeStem(std::string_view name);

// "Logo.ai" -> "Logo", "Untitled-1" -> "Untitled-1".
std::string StemOf(std::string_view fileName);

// Eight hex digits from the full path, the same for C:\Art\Logo.ai and
// c:/art/logo.ai, so two Logo.ai files in different folders stay apart.
std::string PathKey(std::string_view fullPath);

// Eight hex digits for this session's untitled documents.
std::string SessionKey(std::uint64_t seed);

std::string FolderName(std::string_view stem, std::string_view key);

// duplicate > 1 adds "-2", "-3" for snapshots within the same second.
std::string FileName(std::string_view stem, const Stamp& stamp, int duplicate = 1);

// Whether a file name is one of this stem's snapshots, by the pattern
// FileName writes.
bool IsSnapshotOf(std::string_view fileName, std::string_view stem);

struct FileInfo {
    std::string name;
    std::int64_t modified = 0; // file time; any unit that orders
};

// The names to delete so that keep snapshots remain: only names matching
// the stem's pattern, oldest file time first. Nothing else in the folder is
// ever listed.
std::vector<std::string> ToPrune(std::vector<FileInfo> files, std::string_view stem, int keep);

enum class Decision {
    Write,
    NotChanged,       // no new undo step since the last snapshot
    NotModified,      // saved since the change: the file is the backup
    Untitled,         // an untitled document, and includeUnsaved is off
    InSnapshotFolder, // a snapshot opened from the snapshot folder
    Waiting,          // the interval has not passed
    Busy,             // edited within the last idleSeconds
    TooLarge,         // the last snapshot was over skipLargerThanMB
    DiskFull,         // less than minFreeDiskMB left
};

struct Inputs {
    bool changed = false;
    bool modified = false;
    bool untitled = false;
    bool includeUnsaved = true;
    bool insideSnapshotFolder = false;
    double secondsSinceBase = 0; // since the last snapshot, or the first change after none
    double secondsSinceEdit = 0;
    int intervalMinutes = 10;
    int idleSeconds = 5;
    std::optional<std::uint64_t> lastSizeBytes;
    int skipLargerThanMB = 500; // 0: no limit
    std::optional<std::uint64_t> freeBytes;
    int minFreeDiskMB = 1024;
};

Decision Decide(const Inputs& in);
const char* Describe(Decision decision);

} // namespace ipt::snapshot_saver
