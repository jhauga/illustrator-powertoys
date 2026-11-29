#include "platform/Paths.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <knownfolders.h>
#include <shellapi.h>
#include <shlobj.h>

namespace ipt::platform {
namespace {

std::string ToUtf8(const WCHAR* text) {
    if (!text || !*text) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) return {};
    std::string out(static_cast<size_t>(size - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, out.data(), size, nullptr, nullptr);
    return out;
}

// Returns false when the text is not valid UTF-8 or does not fit.
bool ToWide(const std::string& text, WCHAR* out, int capacity) {
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.c_str(), -1, out, capacity) > 0;
}

std::string KnownFolder(REFKNOWNFOLDERID id) {
    PWSTR raw = nullptr;
    std::string out;
    if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_CREATE, nullptr, &raw))) out = ToUtf8(raw);
    CoTaskMemFree(raw);
    return out;
}

// Creates the folder and any missing parents. SHCreateDirectoryExW wants an
// absolute path of at most MAX_PATH characters, which these folders are.
std::string Ensure(const std::string& path) {
    if (path.empty()) return {};
    WCHAR wide[MAX_PATH];
    if (!ToWide(path, wide, MAX_PATH)) return {};
    const int result = SHCreateDirectoryExW(nullptr, wide, nullptr);
    if (result != ERROR_SUCCESS && result != ERROR_ALREADY_EXISTS && result != ERROR_FILE_EXISTS) return {};
    return path;
}

} // namespace

std::string SettingsDirectory() {
    const std::string base = KnownFolder(FOLDERID_RoamingAppData);
    return base.empty() ? std::string() : Ensure(base + "\\illustrator-powertoys");
}

std::string LogsDirectory() {
    const std::string base = KnownFolder(FOLDERID_LocalAppData);
    return base.empty() ? std::string() : Ensure(base + "\\illustrator-powertoys\\logs");
}

std::string DocumentsDirectory() { return KnownFolder(FOLDERID_Documents); }

bool OpenFolder(const std::string& path) {
    WCHAR wide[MAX_PATH];
    if (!ToWide(path, wide, MAX_PATH)) return false;
    const auto result = reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", wide, nullptr, nullptr, SW_SHOWNORMAL));
    return result > 32;
}

std::string EnvironmentValue(const char* name) {
    char buffer[256];
    const DWORD length = GetEnvironmentVariableA(name, buffer, sizeof buffer);
    if (length == 0 || length >= sizeof buffer) return {};
    return std::string(buffer, length);
}

} // namespace ipt::platform
