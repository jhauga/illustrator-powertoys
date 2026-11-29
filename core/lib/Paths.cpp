#include "lib/Paths.h"

#include "lib/Files.h"

namespace ipt {

std::string CorePaths::SettingsFile() const { return files::Join(settingsDir, "settings.json"); }
std::string CorePaths::StateFile() const { return files::Join(settingsDir, "state.json"); }
std::string CorePaths::SentinelFile() const { return files::Join(settingsDir, "startup.sentinel"); }
std::string CorePaths::SafeModeFile() const { return files::Join(settingsDir, "safe-mode"); }

std::string CorePaths::DefaultSnapshotsDir() const {
    return files::Join(files::Join(documentsDir, "Illustrator PowerToys"), "Snapshots");
}

std::string ExpandPathTokens(std::string_view value, const CorePaths& paths) {
    static constexpr std::string_view kDocuments = "{documents}";
    std::string out;
    size_t start = 0;
    while (true) {
        const size_t at = value.find(kDocuments, start);
        if (at == std::string_view::npos) break;
        out.append(value.substr(start, at - start));
        out.append(paths.documentsDir);
        start = at + kDocuments.size();
    }
    out.append(value.substr(start));
#ifdef _WIN32
    for (char& c : out) {
        if (c == '/') c = '\\';
    }
#endif
    return out;
}

} // namespace ipt
