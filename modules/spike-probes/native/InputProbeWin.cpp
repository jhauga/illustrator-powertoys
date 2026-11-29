#ifdef _WIN32

#include "InputProbe.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <chrono>
#include <deque>
#include <mutex>
#include <string>

namespace spike_input {
namespace {

using ipt::Json;

HHOOK gHook = nullptr;
std::mutex gMutex;
std::vector<Json> gQueue;
std::deque<Json> gRecent;

std::string Utf8(const WCHAR* text) {
    if (!text || !*text) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) return {};
    std::string out(static_cast<size_t>(size - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, out.data(), size, nullptr, nullptr);
    return out;
}

char HexDigit(unsigned v) { return static_cast<char>(v < 10 ? '0' + v : 'a' + v - 10); }

std::string Hex(unsigned long long v) {
    std::string s;
    do {
        s.insert(s.begin(), HexDigit(static_cast<unsigned>(v & 0xF)));
        v >>= 4;
    } while (v);
    return "0x" + s;
}

Json WindowInfo(HWND h) {
    WCHAR cls[128] = {};
    WCHAR text[96] = {};
    GetClassNameW(h, cls, 128);
    GetWindowTextW(h, text, 96);
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    RECT r{};
    GetWindowRect(h, &r);
    return Json{ { "hwnd", Hex(reinterpret_cast<unsigned long long>(h)) },
                 { "class", Utf8(cls) },
                 { "text", Utf8(text) },
                 { "pid", pid },
                 { "rect", { r.left, r.top, r.right, r.bottom } },
                 { "style", Hex(static_cast<unsigned long long>(GetWindowLongPtrW(h, GWL_STYLE))) } };
}

// The window and its ancestors up to the top-level window.
Json Chain(HWND h) {
    Json chain = Json::array();
    for (int depth = 0; h && depth < 16; ++depth) {
        chain.push_back(WindowInfo(h));
        h = GetAncestor(h, GA_PARENT);
        if (h == GetDesktopWindow()) break;
    }
    return chain;
}

const char* MessageName(UINT message) {
    switch (message) {
    case WM_MOUSEWHEEL: return "wheel";
    case WM_MOUSEHWHEEL: return "hwheel";
    case WM_LBUTTONDOWN: return "leftDown";
    case WM_RBUTTONDOWN: return "rightDown";
    case WM_MBUTTONDOWN: return "middleDown";
    case WM_NCLBUTTONDOWN: return "leftDownFrame";
    default: return nullptr;
    }
}

LRESULT CALLBACK Proc(int code, WPARAM removal, LPARAM lParam) {
    if (code == HC_ACTION && removal == PM_REMOVE) {
        const MSG* m = reinterpret_cast<const MSG*>(lParam);
        if (const char* name = MessageName(m->message)) {
            const bool wheel = m->message == WM_MOUSEWHEEL || m->message == WM_MOUSEHWHEEL;
            POINT pt = m->pt;
            Json event{ { "event", name },
                        { "pt", { pt.x, pt.y } },
                        { "time", m->time },
                        { "target", Chain(m->hwnd) },
                        { "under", Chain(WindowFromPoint(pt)) } };
            if (wheel) {
                event["delta"] = static_cast<short>(HIWORD(m->wParam));
                event["keys"] = static_cast<unsigned>(LOWORD(m->wParam));
            }
            std::lock_guard lock(gMutex);
            if (gQueue.size() < 20000) gQueue.push_back(event);
            if (!wheel) {
                gRecent.push_back(event);
                while (gRecent.size() > 32) gRecent.pop_front();
            }
        }
    }
    return CallNextHookEx(gHook, code, removal, lParam);
}

} // namespace

bool Start() {
    if (gHook) return true;
    gHook = SetWindowsHookExW(WH_GETMESSAGE, Proc, nullptr, GetCurrentThreadId());
    return gHook != nullptr;
}

void Stop() {
    if (gHook) UnhookWindowsHookEx(gHook);
    gHook = nullptr;
}

bool Running() { return gHook != nullptr; }

std::vector<Json> Drain() {
    std::lock_guard lock(gMutex);
    std::vector<Json> out;
    out.swap(gQueue);
    return out;
}

std::vector<Json> Recent(size_t n) {
    std::lock_guard lock(gMutex);
    const size_t start = gRecent.size() > n ? gRecent.size() - n : 0;
    return std::vector<Json>(gRecent.begin() + static_cast<long>(start), gRecent.end());
}

std::vector<std::string> HeldModifiers() {
    // The key state as of the message being handled, so a shortcut's keys
    // still count when the command runs from its key-down.
    std::vector<std::string> held;
    if (GetKeyState(VK_CONTROL) & 0x8000) held.push_back("Ctrl");
    if (GetKeyState(VK_MENU) & 0x8000) held.push_back("Alt");
    if (GetKeyState(VK_SHIFT) & 0x8000) held.push_back("Shift");
    return held;
}

} // namespace spike_input

#endif
