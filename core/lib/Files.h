// File helpers with UTF-8 paths. They live in the logic library, which builds
// with the default wchar_t, so std::filesystem is safe to use here. On
// Windows, paths too long for the classic limit get the \\?\ form.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ipt::files {

bool Exists(const std::string& path);
bool IsDirectory(const std::string& path);
bool CreateDirectories(const std::string& path);
std::optional<std::string> Read(const std::string& path);

// Writes path.tmp, flushes it, then renames it over path, so a reader sees
// the old file or the new one and never half of either.
bool WriteAtomic(const std::string& path, std::string_view data, std::string* error = nullptr);

bool Append(const std::string& path, std::string_view data);
bool Rename(const std::string& from, const std::string& to);
bool Remove(const std::string& path);
std::optional<std::uintmax_t> Size(const std::string& path);
// An opaque stamp that changes when the file is written.
std::optional<std::int64_t> ModifiedStamp(const std::string& path);
// File names (not paths) in a folder.
std::vector<std::string> List(const std::string& directory);

struct Entry {
    std::string name;
    bool directory = false;
    std::uintmax_t size = 0;
    std::int64_t modified = 0; // the same stamp as ModifiedStamp
};
// Every entry of a folder, with sizes and file times.
std::vector<Entry> ListEntries(const std::string& directory);

// Bytes free for this user on the volume holding path (or its nearest
// existing parent).
std::optional<std::uintmax_t> FreeSpace(const std::string& path);

std::string Join(std::string_view folder, std::string_view name);

} // namespace ipt::files
