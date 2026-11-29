#include "lib/Files.h"

#include <filesystem>
#include <fstream>
#include <system_error>

namespace fs = std::filesystem;

namespace ipt::files {
namespace {

fs::path FromUtf8(const std::string& utf8) {
    return fs::path(std::u8string(reinterpret_cast<const char8_t*>(utf8.data()), utf8.size()));
}

#ifdef _WIN32
// Absolute paths near MAX_PATH take the \\?\ form, which has no length limit
// but no "/" or relative parts either.
constexpr size_t kLongPath = 240;

std::string LongForm(std::string path) {
    if (path.size() < kLongPath || path.rfind("\\\\?\\", 0) == 0) return path;
    for (char& c : path) {
        if (c == '/') c = '\\';
    }
    const bool drive = path.size() > 2 && ((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')) &&
                       path[1] == ':' && path[2] == '\\';
    if (drive) return "\\\\?\\" + path;
    if (path.rfind("\\\\", 0) == 0) return "\\\\?\\UNC\\" + path.substr(2);
    return path;
}
#endif

fs::path P(const std::string& utf8) {
#ifdef _WIN32
    return FromUtf8(LongForm(utf8));
#else
    return FromUtf8(utf8);
#endif
}

std::string U(const fs::path& path) {
    const std::u8string s = path.u8string();
    return std::string(reinterpret_cast<const char*>(s.data()), s.size());
}

} // namespace

bool Exists(const std::string& path) {
    std::error_code ec;
    return fs::exists(P(path), ec);
}

bool IsDirectory(const std::string& path) {
    std::error_code ec;
    return fs::is_directory(P(path), ec);
}

bool CreateDirectories(const std::string& path) {
    std::error_code ec;
    fs::create_directories(P(path), ec);
    return fs::is_directory(P(path), ec);
}

std::optional<std::string> Read(const std::string& path) {
    std::ifstream in(P(path), std::ios::binary);
    if (!in) return std::nullopt;
    std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (in.bad()) return std::nullopt;
    return data;
}

bool WriteAtomic(const std::string& path, std::string_view data, std::string* error) {
    const fs::path target = P(path);
    fs::path tmp = target;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) {
            if (error) *error = "cannot write " + U(tmp);
            return false;
        }
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
        out.flush();
        if (!out) {
            if (error) *error = "writing " + U(tmp) + " failed";
            return false;
        }
    }
    std::error_code ec;
    fs::rename(tmp, target, ec);
    if (ec) {
        if (error) *error = "cannot replace " + path + ": " + ec.message();
        fs::remove(tmp, ec);
        return false;
    }
    return true;
}

bool Append(const std::string& path, std::string_view data) {
    std::ofstream out(P(path), std::ios::binary | std::ios::app);
    if (!out) return false;
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    return static_cast<bool>(out);
}

bool Rename(const std::string& from, const std::string& to) {
    std::error_code ec;
    fs::rename(P(from), P(to), ec);
    return !ec;
}

bool Remove(const std::string& path) {
    std::error_code ec;
    return fs::remove(P(path), ec) && !ec;
}

std::optional<std::uintmax_t> Size(const std::string& path) {
    std::error_code ec;
    const auto size = fs::file_size(P(path), ec);
    if (ec) return std::nullopt;
    return size;
}

std::optional<std::int64_t> ModifiedStamp(const std::string& path) {
    std::error_code ec;
    const auto time = fs::last_write_time(P(path), ec);
    if (ec) return std::nullopt;
    return static_cast<std::int64_t>(time.time_since_epoch().count());
}

std::vector<std::string> List(const std::string& directory) {
    std::vector<std::string> names;
    std::error_code ec;
    for (fs::directory_iterator it(P(directory), ec), end; !ec && it != end; it.increment(ec)) {
        names.push_back(U(it->path().filename()));
    }
    return names;
}

std::vector<Entry> ListEntries(const std::string& directory) {
    std::vector<Entry> entries;
    std::error_code ec;
    for (fs::directory_iterator it(P(directory), ec), end; !ec && it != end; it.increment(ec)) {
        Entry entry;
        entry.name = U(it->path().filename());
        std::error_code ignored;
        entry.directory = it->is_directory(ignored);
        if (!entry.directory) entry.size = it->file_size(ignored);
        const auto time = it->last_write_time(ignored);
        entry.modified = static_cast<std::int64_t>(time.time_since_epoch().count());
        entries.push_back(std::move(entry));
    }
    return entries;
}

std::optional<std::uintmax_t> FreeSpace(const std::string& path) {
    fs::path probe = P(path);
    std::error_code ec;
    while (!probe.empty() && !fs::exists(probe, ec)) {
        const fs::path parent = probe.parent_path();
        if (parent == probe) break;
        probe = parent;
    }
    const fs::space_info info = fs::space(probe, ec);
    if (ec) return std::nullopt;
    return info.available;
}

std::string Join(std::string_view folder, std::string_view name) {
#ifdef _WIN32
    const char sep = '\\';
#else
    const char sep = '/';
#endif
    std::string out(folder);
    if (!out.empty() && out.back() != '\\' && out.back() != '/') out += sep;
    out += name;
    return out;
}

} // namespace ipt::files
