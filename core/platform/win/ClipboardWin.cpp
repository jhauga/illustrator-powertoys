#include "platform/Clipboard.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstring>
#include <vector>

namespace ipt::platform {
namespace {

std::string WithCrLf(const std::string& text) {
    std::string out;
    out.reserve(text.size() + 8);
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\n' && (i == 0 || text[i - 1] != '\r')) out += '\r';
        out += text[i];
    }
    return out;
}

std::string WithoutCr(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n') continue;
        out += text[i];
    }
    return out;
}

// Other programs (clipboard history among them) open the clipboard for a
// moment after each change; wait up to 50 ms for them, in short steps.
bool OpenWithRetry() {
    for (int i = 0; i < 5; ++i) {
        if (OpenClipboard(nullptr)) return true;
        Sleep(10);
    }
    return false;
}

} // namespace

bool SetClipboardText(const std::string& text) {
    const std::string crlf = WithCrLf(text);
    const int length = MultiByteToWideChar(CP_UTF8, 0, crlf.c_str(), -1, nullptr, 0);
    if (length <= 0) return false;
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, static_cast<SIZE_T>(length) * sizeof(WCHAR));
    if (!memory) return false;
    auto* wide = static_cast<WCHAR*>(GlobalLock(memory));
    if (!wide) {
        GlobalFree(memory);
        return false;
    }
    MultiByteToWideChar(CP_UTF8, 0, crlf.c_str(), -1, wide, length);
    GlobalUnlock(memory);
    if (!OpenWithRetry()) {
        GlobalFree(memory);
        return false;
    }
    EmptyClipboard();
    const bool placed = SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
    CloseClipboard();
    if (!placed) GlobalFree(memory); // owned by the clipboard only once placed
    return placed;
}

std::optional<std::string> ClipboardText() {
    if (!OpenWithRetry()) return std::nullopt;
    std::optional<std::string> out;
    if (HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
        if (const auto* wide = static_cast<const WCHAR*>(GlobalLock(data))) {
            const int size = WideCharToMultiByte(CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
            if (size > 0) {
                std::string utf8(static_cast<size_t>(size - 1), '\0');
                WideCharToMultiByte(CP_UTF8, 0, wide, -1, utf8.data(), size, nullptr, nullptr);
                out = WithoutCr(utf8);
            }
            GlobalUnlock(data);
        }
    }
    CloseClipboard();
    return out;
}

void Beep() { MessageBeep(MB_OK); }

} // namespace ipt::platform
