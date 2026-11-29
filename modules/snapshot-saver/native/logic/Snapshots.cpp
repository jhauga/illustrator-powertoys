#include "Snapshots.h"

#include <algorithm>
#include <cstdio>

namespace ipt::snapshot_saver {
namespace {

constexpr size_t kMaxStemBytes = 80;
constexpr std::uint64_t kMB = 1024ull * 1024ull;

char Lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

bool SameIgnoringCase(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (Lower(a[i]) != Lower(b[i])) return false;
    }
    return true;
}

bool IsDeviceName(std::string_view stem) {
    // A device name with any extension is still the device: "CON.backup".
    const std::string_view base = stem.substr(0, stem.find('.'));
    for (const char* name : { "CON", "PRN", "AUX", "NUL" }) {
        if (SameIgnoringCase(base, name)) return true;
    }
    if (base.size() == 4 && base[3] >= '1' && base[3] <= '9') {
        return SameIgnoringCase(base.substr(0, 3), "COM") || SameIgnoringCase(base.substr(0, 3), "LPT");
    }
    return false;
}

bool Digits(std::string_view text, size_t at, size_t count) {
    if (at + count > text.size()) return false;
    for (size_t i = at; i < at + count; ++i) {
        if (text[i] < '0' || text[i] > '9') return false;
    }
    return true;
}

std::string Hex8(std::uint32_t value) {
    char text[9];
    std::snprintf(text, sizeof(text), "%08x", value);
    return text;
}

} // namespace

std::string SanitizeStem(std::string_view name) {
    std::string out;
    for (const char ch : name) {
        const auto u = static_cast<unsigned char>(ch);
        const bool bad = u < 0x20 || u == 0x7F || std::string_view("<>:\"/\\|?*").find(ch) != std::string_view::npos;
        out += bad ? '_' : ch;
    }
    while (!out.empty() && (out.back() == '.' || out.back() == ' ')) out.pop_back();
    const size_t first = out.find_first_not_of(' ');
    out = first == std::string::npos ? std::string() : out.substr(first);
    if (out.size() > kMaxStemBytes) {
        size_t cut = kMaxStemBytes;
        while (cut > 0 && (static_cast<unsigned char>(out[cut]) & 0xC0) == 0x80) --cut; // not inside a character
        out.resize(cut);
        while (!out.empty() && (out.back() == '.' || out.back() == ' ')) out.pop_back();
    }
    if (out.empty()) out = "Untitled";
    if (IsDeviceName(out)) out += "_";
    return out;
}

std::string StemOf(std::string_view fileName) {
    const size_t slash = fileName.find_last_of("/\\");
    if (slash != std::string_view::npos) fileName = fileName.substr(slash + 1);
    const size_t dot = fileName.rfind('.');
    if (dot != std::string_view::npos && dot > 0) fileName = fileName.substr(0, dot);
    return std::string(fileName);
}

std::string PathKey(std::string_view fullPath) {
    std::uint32_t hash = 2166136261u; // FNV-1a
    for (char c : fullPath) {
        c = c == '\\' ? '/' : Lower(c);
        hash ^= static_cast<unsigned char>(c);
        hash *= 16777619u;
    }
    return Hex8(hash);
}

std::string SessionKey(std::uint64_t seed) {
    // SplitMix64, folded to 32 bits.
    std::uint64_t z = seed + 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return Hex8(static_cast<std::uint32_t>(z ^ (z >> 32)));
}

std::string FolderName(std::string_view stem, std::string_view key) { return std::string(stem) + "--" + std::string(key); }

std::string FileName(std::string_view stem, const Stamp& s, int duplicate) {
    char text[32];
    std::snprintf(text, sizeof(text), "%04d-%02d-%02d_%02d-%02d-%02d", s.year, s.month, s.day, s.hour, s.minute, s.second);
    std::string out = std::string(stem) + "--" + text;
    if (duplicate > 1) out += "-" + std::to_string(duplicate);
    return out + ".ai";
}

bool IsSnapshotOf(std::string_view name, std::string_view stem) {
    const std::string prefix = std::string(stem) + "--";
    if (name.size() < prefix.size() + 19 + 3 || name.compare(0, prefix.size(), prefix) != 0) return false;
    if (!SameIgnoringCase(name.substr(name.size() - 3), ".ai")) return false;
    const std::string_view rest = name.substr(prefix.size(), name.size() - prefix.size() - 3);
    // 2026-11-28_14-05-33, then an optional -N
    if (!(Digits(rest, 0, 4) && rest[4] == '-' && Digits(rest, 5, 2) && rest[7] == '-' && Digits(rest, 8, 2) && rest[10] == '_' &&
          Digits(rest, 11, 2) && rest[13] == '-' && Digits(rest, 14, 2) && rest[16] == '-' && Digits(rest, 17, 2))) {
        return false;
    }
    if (rest.size() == 19) return true;
    return rest.size() > 20 && rest[19] == '-' && Digits(rest, 20, rest.size() - 20);
}

std::vector<std::string> ToPrune(std::vector<FileInfo> files, std::string_view stem, int keep) {
    files.erase(std::remove_if(files.begin(), files.end(), [&](const FileInfo& f) { return !IsSnapshotOf(f.name, stem); }),
                files.end());
    std::sort(files.begin(), files.end(), [](const FileInfo& a, const FileInfo& b) {
        return a.modified != b.modified ? a.modified < b.modified : a.name < b.name;
    });
    std::vector<std::string> out;
    const size_t kept = static_cast<size_t>(std::max(keep, 1));
    for (size_t i = 0; i + kept < files.size(); ++i) out.push_back(files[i].name);
    return out;
}

Decision Decide(const Inputs& in) {
    if (!in.changed) return Decision::NotChanged;
    if (!in.modified) return Decision::NotModified;
    if (in.untitled && !in.includeUnsaved) return Decision::Untitled;
    if (in.insideSnapshotFolder) return Decision::InSnapshotFolder;
    if (in.secondsSinceBase < in.intervalMinutes * 60.0) return Decision::Waiting;
    if (in.secondsSinceEdit < in.idleSeconds) return Decision::Busy;
    if (in.skipLargerThanMB > 0 && in.lastSizeBytes && *in.lastSizeBytes > static_cast<std::uint64_t>(in.skipLargerThanMB) * kMB) {
        return Decision::TooLarge;
    }
    if (in.freeBytes && *in.freeBytes < static_cast<std::uint64_t>(in.minFreeDiskMB) * kMB) return Decision::DiskFull;
    return Decision::Write;
}

const char* Describe(Decision d) {
    switch (d) {
    case Decision::Write: return "due";
    case Decision::NotChanged: return "no change since the last snapshot";
    case Decision::NotModified: return "saved since the last change";
    case Decision::Untitled: return "untitled documents are left out";
    case Decision::InSnapshotFolder: return "it was opened from the snapshot folder";
    case Decision::Waiting: return "the interval has not passed";
    case Decision::Busy: return "still being edited";
    case Decision::TooLarge: return "the last snapshot was over the size limit";
    case Decision::DiskFull: return "the disk is nearly full";
    }
    return "";
}

} // namespace ipt::snapshot_saver
