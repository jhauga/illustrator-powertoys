// Where the core keeps its files, given the system's per-user folders.
#pragma once

#include <string>
#include <string_view>

namespace ipt {

struct CorePaths {
    std::string settingsDir;  // %APPDATA%\illustrator-powertoys
    std::string logsDir;      // %LOCALAPPDATA%\illustrator-powertoys\logs
    std::string documentsDir; // the user's Documents folder

    std::string SettingsFile() const;
    std::string StateFile() const;
    std::string SentinelFile() const;  // present while a start is in progress
    std::string SafeModeFile() const;  // a person creates it to force safe mode
    std::string DefaultSnapshotsDir() const;
};

// Replaces {documents} in a path setting's value.
std::string ExpandPathTokens(std::string_view value, const CorePaths& paths);

} // namespace ipt
