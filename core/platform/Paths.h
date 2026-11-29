// Per-user folders and small system calls, one implementation per system
// (win/PathsWin.cpp, mac/PathsMac.mm).
//
// Paths are UTF-8 std::string. The plug-in builds with /Zc:wchar_t- on
// Windows, as the SDK samples do, so code here stays away from
// std::filesystem and std::wstring, whose compiled parts in the C++ runtime
// expect a built-in wchar_t. File reading and writing live in the logic
// library (lib/Files.h), which builds with the default.
#pragma once

#include <string>

namespace ipt::platform {

// The folder for settings.json and state.json, created if missing:
// %APPDATA%\illustrator-powertoys or
// ~/Library/Application Support/illustrator-powertoys. Empty on failure.
std::string SettingsDirectory();

// The folder for log files, created if missing:
// %LOCALAPPDATA%\illustrator-powertoys\logs or
// ~/Library/Logs/illustrator-powertoys. Empty on failure.
std::string LogsDirectory();

// The user's Documents folder. Empty on failure.
std::string DocumentsDirectory();

// Shows a folder in Explorer or Finder.
bool OpenFolder(const std::string& path);

// An environment variable of the Illustrator process, or empty.
std::string EnvironmentValue(const char* name);

} // namespace ipt::platform
