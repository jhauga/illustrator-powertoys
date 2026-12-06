// PowerToys' own HTML windows on Windows: top-level windows of CEP's class
// in this process, told apart by their title (an extension's Menu text);
// and the page of a panel docked in Illustrator's window, found by where
// it is on the screen.

#include "platform/OwnWindows.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cstdlib>

namespace ipt::platform {
namespace {

constexpr const wchar_t* kCepClass = L"PLUGPLUG_UI_NATIVE_WINDOW_CLASS_NAME";

std::wstring Wide(const std::string& text) {
    if (text.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring out(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), n);
    return out;
}

struct Search {
    std::wstring title;
    HWND found = nullptr;
};

BOOL CALLBACK Visit(HWND h, LPARAM context) {
    auto* s = reinterpret_cast<Search*>(context);
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId()) return TRUE;
    wchar_t cls[64];
    if (GetClassNameW(h, cls, 64) <= 0 || wcscmp(cls, kCepClass) != 0) return TRUE;
    wchar_t title[256];
    const int n = GetWindowTextW(h, title, 256);
    if (n > 0 && s->title == std::wstring(title, static_cast<std::size_t>(n))) {
        s->found = h;
        return FALSE;
    }
    return TRUE;
}

HWND Find(const std::string& title) {
    Search s{ Wide(title) };
    EnumWindows(Visit, reinterpret_cast<LPARAM>(&s));
    return s.found;
}

BOOL CALLBACK FindPage(HWND h, LPARAM context) {
    wchar_t cls[64];
    if (GetClassNameW(h, cls, 64) > 0 && wcscmp(cls, L"Chrome_RenderWidgetHostHWND") == 0) {
        *reinterpret_cast<HWND*>(context) = h;
        return FALSE;
    }
    return TRUE;
}

// A click, as a person's would, gives the page the keyboard; it lands on
// the page's top-left corner, which the page keeps clear of controls.
void ClickCorner(HWND page) {
    const LPARAM corner = MAKELPARAM(1, 1);
    PostMessageW(page, WM_LBUTTONDOWN, MK_LBUTTON, corner);
    PostMessageW(page, WM_LBUTTONUP, 0, corner);
}

// A window CEP shows again gets no keyboard: the page is not told it has
// the focus, and keys go nowhere.
void FocusPage(HWND window) {
    HWND page = nullptr;
    EnumChildWindows(window, FindPage, reinterpret_cast<LPARAM>(&page));
    if (page) ClickCorner(page);
}

// A page by its place on the screen. A page measures its size as its
// window has it, but not always its place: CEF can still report where the
// panel was first made, before Illustrator docked or moved it. So the
// size decides, among the pages shown (a panel behind another tab of its
// dock is not), and the nearest corner breaks a tie.
struct PageAt {
    RECT want{};
    HWND found = nullptr;
    long distance = 0;
};

BOOL CALLBACK VisitPage(HWND h, LPARAM context) {
    auto* s = reinterpret_cast<PageAt*>(context);
    wchar_t cls[64];
    if (!IsWindowVisible(h) || GetClassNameW(h, cls, 64) <= 0 || wcscmp(cls, L"Chrome_RenderWidgetHostHWND") != 0) {
        return TRUE;
    }
    RECT r{};
    if (!GetWindowRect(h, &r)) return TRUE;
    const long dw = std::labs((r.right - r.left) - (s->want.right - s->want.left));
    const long dh = std::labs((r.bottom - r.top) - (s->want.bottom - s->want.top));
    if (dw > 3 || dh > 3) return TRUE;
    const long distance = std::labs(r.left - s->want.left) + std::labs(r.top - s->want.top);
    if (!s->found || distance < s->distance) {
        s->found = h;
        s->distance = distance;
    }
    return TRUE;
}

// Every page inside this process's windows: docked panels are inside
// Illustrator's own window, floating ones inside a palette window.
BOOL CALLBACK VisitTop(HWND h, LPARAM context) {
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid == GetCurrentProcessId() && IsWindowVisible(h)) EnumChildWindows(h, VisitPage, context);
    return TRUE;
}

// The window is in front with the keyboard in its page, as CEP leaves a
// window it has just made.
bool PageHasKeyboard(HWND window) {
    GUITHREADINFO info{};
    info.cbSize = sizeof(info);
    if (GetForegroundWindow() != window || !GetGUIThreadInfo(0, &info) || !info.hwndFocus) return false;
    return info.hwndFocus != window && IsChild(window, info.hwndFocus);
}

} // namespace

bool ShowOwnWindow(const std::string& title, bool show, void* appWindow) {
    const HWND h = Find(title);
    if (!h) return false;
    const HWND app = static_cast<HWND>(appWindow);
    if (!show) {
        ShowWindow(h, SW_HIDE);
        if (app && IsWindow(app)) SetForegroundWindow(app);
        return true;
    }
    // Activating the window again would take the keyboard from its page.
    const bool kept = PageHasKeyboard(h);
    RECT own{}, frame{};
    if (app && IsWindow(app) && GetWindowRect(h, &own) && GetWindowRect(app, &frame)) {
        const LONG width = own.right - own.left;
        const LONG x = frame.left + std::max<LONG>(0, (frame.right - frame.left - width) / 2);
        const LONG y = frame.top + std::max<LONG>(48, (frame.bottom - frame.top) / 8);
        SetWindowPos(h, HWND_TOP, x, y, 0, 0, SWP_NOSIZE | SWP_SHOWWINDOW | (kept ? SWP_NOACTIVATE : 0));
    }
    if (kept) return true;
    ShowWindow(h, SW_SHOW);
    SetForegroundWindow(h);
    FocusPage(h);
    return true;
}

bool FocusPageAt(int left, int top, int width, int height) {
    if (width <= 0 || height <= 0) return false;
    PageAt s;
    s.want = RECT{ left, top, left + width, top + height };
    EnumWindows(VisitTop, reinterpret_cast<LPARAM>(&s));
    if (!s.found) return false;
    // The page has it already (Chrome keeps it in the page's parent
    // window): a click would only move the focus inside the page.
    GUITHREADINFO info{};
    info.cbSize = sizeof(info);
    if (GetGUIThreadInfo(0, &info) && info.hwndFocus &&
        (info.hwndFocus == s.found || info.hwndFocus == GetParent(s.found))) {
        return true;
    }
    ClickCorner(s.found);
    return true;
}

bool OwnWindowOpen(const std::string& title) { return Find(title) != nullptr; }

bool OwnWindowVisible(const std::string& title) {
    const HWND h = Find(title);
    return h && IsWindowVisible(h);
}

} // namespace ipt::platform
