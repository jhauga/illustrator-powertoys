// The input hook on Windows: a WH_GETMESSAGE hook on Illustrator's main
// thread, which sees each posted message as it leaves the queue and can
// rewrite it. Wheel deltas are rescaled in the message itself (the high
// word of wParam), keeping what rounding leaves over per window.
//
// Wheel messages over CEP panels and windows never come through this
// thread (spike S1), so the hook cannot reach them.

#include "platform/InputHook.h"

#include "lib/WheelScale.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>

#include <chrono>
#include <cstring>

namespace ipt::platform {
namespace {

constexpr int kMaxDepth = 16;
constexpr int kClassLength = 96;

HHOOK g_hook = nullptr;
InputSink g_sink;
const WindowRules* g_rules = nullptr;
WheelScaler g_scaler;

// The last window classified, briefly: wheel events come in bursts.
HWND g_lastWindow = nullptr;
WindowKind g_lastKind = WindowKind::Other;
ULONGLONG g_lastAt = 0;

double Seconds() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

bool Ours(HWND h) {
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    return pid == GetCurrentProcessId();
}

WindowKind Classify(HWND h) {
    if (!h || !g_rules) return WindowKind::Other;
    const ULONGLONG now = GetTickCount64();
    if (h == g_lastWindow && now - g_lastAt < 1000) return g_lastKind;
    char names[kMaxDepth][kClassLength];
    const char* chain[kMaxDepth];
    int count = 0;
    const HWND desktop = GetDesktopWindow();
    for (HWND w = h; w && w != desktop && count < kMaxDepth; w = GetAncestor(w, GA_PARENT)) {
        if (GetClassNameA(w, names[count], kClassLength) <= 0) names[count][0] = '\0';
        chain[count] = names[count];
        ++count;
    }
    g_lastWindow = h;
    g_lastKind = g_rules->Classify(chain, static_cast<std::size_t>(count));
    g_lastAt = now;
    return g_lastKind;
}

// The window under a point, when it is ours or sits inside one of ours (an
// HTML panel's page belongs to the CEP process but is hosted in our panel
// frame, spike S4); else the message's own window (Illustrator behind
// another program's window, or a posted message).
HWND Under(POINT pt, HWND fallback) {
    const HWND h = WindowFromPoint(pt);
    if (!h) return fallback;
    if (Ours(h)) return h;
    const HWND root = GetAncestor(h, GA_ROOT);
    return root && Ours(root) ? h : fallback;
}

// The kind of window at a wheel event's point, kept a quarter of a second:
// a burst of wheel events comes from one place, and finding the window
// under a point is the costliest part of an event (budget: under 50
// microseconds each).
POINT g_wheelPoint{ -1, -1 };
HWND g_wheelWindow = nullptr;
WindowKind g_wheelKind = WindowKind::Other;
ULONGLONG g_wheelAt = 0;

// A wheel message goes to the window under the pointer (unless Windows is
// set to send it to the focus window), so when the pointer is inside the
// message's own window, that is the one. Asking which window is under a
// point sends hit tests through Illustrator's own window procedures, which
// took 80 to 360 microseconds with Illustrator in front. The frame itself
// is asked about, as for clicks over a CEP panel.
bool AtPointer(HWND h, POINT pt, RECT& rect) {
    if (!h || !Ours(h) || GetAncestor(h, GA_ROOT) == h) return false;
    return GetWindowRect(h, &rect) && PtInRect(&rect, pt);
}

// That window, its rectangle and kind, kept while wheel events keep coming
// over it: the next one makes no system call at all, and those can wait
// on other threads with Illustrator in front.
HWND g_atWindow = nullptr;
RECT g_atRect{};
WindowKind g_atKind = WindowKind::Other;
ULONGLONG g_atAt = 0;

WindowKind KindAt(POINT pt, HWND hwnd) {
    const ULONGLONG now = GetTickCount64();
    if (hwnd && hwnd == g_atWindow && PtInRect(&g_atRect, pt) && now - g_atAt < 2000) {
        g_atAt = now;
        return g_atKind;
    }
    RECT rect{};
    if (AtPointer(hwnd, pt, rect)) {
        g_atWindow = hwnd;
        g_atRect = rect;
        g_atKind = Classify(hwnd);
        g_atAt = now;
        return g_atKind;
    }
    if (pt.x == g_wheelPoint.x && pt.y == g_wheelPoint.y && hwnd == g_wheelWindow && now - g_wheelAt < 250) return g_wheelKind;
    g_wheelKind = Classify(Under(pt, hwnd));
    g_wheelPoint = pt;
    g_wheelWindow = hwnd;
    g_wheelAt = now;
    return g_wheelKind;
}

unsigned Modifiers(WORD keys) {
    unsigned mods = 0;
    if (keys & MK_CONTROL) mods |= kModCtrl;
    if (keys & MK_SHIFT) mods |= kModShift;
    if (GetKeyState(VK_MENU) & 0x8000) mods |= kModAlt; // the wheel message does not carry Alt
    return mods;
}

void OnWheel(MSG* m) {
    const WheelTimer timed;
    const short delta = static_cast<short>(HIWORD(m->wParam));
    const WORD keys = LOWORD(m->wParam);
    POINT pt{ GET_X_LPARAM(m->lParam), GET_Y_LPARAM(m->lParam) };
    WheelEvent e;
    e.horizontal = m->message == WM_MOUSEHWHEEL;
    e.delta = delta;
    e.lines = delta / static_cast<double>(WHEEL_DELTA) * 3.0;
    e.precise = delta % WHEEL_DELTA != 0;
    e.modifiers = Modifiers(keys);
    e.window = KindAt(pt, m->hwnd);
    e.seconds = Seconds();
    const WheelResult r = g_sink.wheel(g_sink.context, e);
    const int scaled = g_scaler.Scale(delta, r.factor, reinterpret_cast<std::uintptr_t>(m->hwnd));
    WORD newKeys = keys;
    if (r.removeModifiers & kModCtrl) newKeys &= static_cast<WORD>(~MK_CONTROL);
    if (r.removeModifiers & kModShift) newKeys &= static_cast<WORD>(~MK_SHIFT);
    if (scaled != delta || newKeys != keys) {
        m->wParam = MAKEWPARAM(newKeys, static_cast<WORD>(static_cast<short>(scaled)));
    }
    if (g_sink.applied) g_sink.applied(g_sink.context, e, r, scaled);
}

void OnPointer(MSG* m) {
    if (!g_sink.pointer) return;
    PointerEvent e;
    e.button = m->message == WM_RBUTTONDOWN || m->message == WM_NCRBUTTONDOWN ? 1
               : m->message == WM_MBUTTONDOWN                                 ? 2
                                                                              : 0;
    e.x = m->pt.x;
    e.y = m->pt.y;
    e.modifiers = (GetKeyState(VK_CONTROL) & 0x8000 ? kModCtrl : 0u) | (GetKeyState(VK_SHIFT) & 0x8000 ? kModShift : 0u) |
                  (GetKeyState(VK_MENU) & 0x8000 ? kModAlt : 0u);
    e.window = Classify(Under(m->pt, m->hwnd));
    e.seconds = Seconds();
    g_sink.pointer(g_sink.context, e);
}

LRESULT CALLBACK Proc(int code, WPARAM removal, LPARAM lParam) {
    if (code == HC_ACTION && removal == PM_REMOVE && g_sink.wheel) {
        MSG* m = reinterpret_cast<MSG*>(lParam);
        switch (m->message) {
        case WM_MOUSEWHEEL:
        case WM_MOUSEHWHEEL: OnWheel(m); break;
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
        case WM_NCLBUTTONDOWN:
        case WM_NCRBUTTONDOWN: OnPointer(m); break;
        default: break;
        }
    }
    return CallNextHookEx(g_hook, code, removal, lParam);
}

// For PostTestWheel: our largest visible window of a kind.
struct Search {
    WindowKind kind;
    HWND best = nullptr;
    LONG area = 0;
};

void Consider(HWND h, Search& s) {
    if (!IsWindowVisible(h)) return;
    g_lastWindow = nullptr; // classify afresh
    if (Classify(h) != s.kind) return;
    RECT r{};
    GetWindowRect(h, &r);
    const LONG area = (r.right - r.left) * (r.bottom - r.top);
    if (area > s.area) {
        s.area = area;
        s.best = h;
    }
}

BOOL CALLBACK EachChild(HWND h, LPARAM p) {
    Consider(h, *reinterpret_cast<Search*>(p));
    return TRUE;
}

BOOL CALLBACK EachTop(HWND h, LPARAM p) {
    if (!Ours(h)) return TRUE;
    Consider(h, *reinterpret_cast<Search*>(p));
    EnumChildWindows(h, EachChild, p);
    return TRUE;
}

} // namespace

bool StartInputHook(const InputSink& sink, const WindowRules* rules) {
    if (g_hook) return true;
    g_sink = sink;
    g_rules = rules;
    g_scaler.Reset();
    g_lastWindow = nullptr;
    g_atWindow = nullptr;
    g_wheelWindow = nullptr;
    g_hook = SetWindowsHookExA(WH_GETMESSAGE, Proc, nullptr, GetCurrentThreadId());
    return g_hook != nullptr;
}

void StopInputHook() {
    if (g_hook) UnhookWindowsHookEx(g_hook);
    g_hook = nullptr;
    g_sink = InputSink{};
}

bool InputHookRunning() { return g_hook != nullptr; }

bool PostTestWheel(WindowKind kind, int delta, bool horizontal, unsigned modifiers, std::string& error) {
    if (!g_rules) {
        error = "the input hook has no window rules";
        return false;
    }
    Search s{ kind };
    EnumWindows(EachTop, reinterpret_cast<LPARAM>(&s));
    if (!s.best) {
        error = std::string("no visible window of the kind ") + WindowKindName(kind);
        return false;
    }
    RECT r{};
    GetWindowRect(s.best, &r);
    const int x = (r.left + r.right) / 2;
    const int y = (r.top + r.bottom) / 2;
    WORD keys = 0;
    if (modifiers & kModCtrl) keys |= MK_CONTROL;
    if (modifiers & kModShift) keys |= MK_SHIFT;
    const WPARAM w = MAKEWPARAM(keys, static_cast<WORD>(static_cast<short>(delta)));
    const LPARAM l = MAKELPARAM(static_cast<WORD>(static_cast<short>(x)), static_cast<WORD>(static_cast<short>(y)));
    if (!PostMessageA(s.best, horizontal ? WM_MOUSEHWHEEL : WM_MOUSEWHEEL, w, l)) {
        error = "the message could not be posted";
        return false;
    }
    return true;
}

} // namespace ipt::platform
