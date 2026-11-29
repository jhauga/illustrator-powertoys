// The main-loop queue on Windows: a message-only window of the plug-in's
// own, and a posted message that runs whatever is waiting when Illustrator's
// message loop dispatches it.

#include "platform/MainLoop.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <deque>
#include <map>
#include <mutex>

namespace ipt::platform {
namespace {

constexpr UINT kRunMessage = WM_APP + 0x1A7;
constexpr const char* kClassName = "IllustratorPowerToysMainLoop";

HWND g_window = nullptr;
HINSTANCE g_instance = nullptr;
std::mutex g_mutex;
std::deque<std::function<void()>> g_queue;
std::map<UINT_PTR, std::function<void()>> g_later;
UINT_PTR g_nextTimer = 1;

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_TIMER) {
        KillTimer(window, wParam);
        std::function<void()> fn;
        {
            std::lock_guard lock(g_mutex);
            const auto it = g_later.find(wParam);
            if (it == g_later.end()) return 0;
            fn = std::move(it->second);
            g_later.erase(it);
        }
        try {
            fn();
        } catch (...) {
            // Nothing may leave a window procedure.
        }
        return 0;
    }
    if (message != kRunMessage) return DefWindowProcA(window, message, wParam, lParam);
    std::deque<std::function<void()>> work;
    {
        std::lock_guard lock(g_mutex);
        work.swap(g_queue);
    }
    for (auto& fn : work) {
        try {
            fn();
        } catch (...) {
            // Nothing may leave a window procedure.
        }
    }
    return 0;
}

HINSTANCE ThisModule() {
    HMODULE module = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCSTR>(&WindowProc), &module);
    return module;
}

} // namespace

bool StartMainLoopQueue() {
    if (g_window) return true;
    g_instance = ThisModule();
    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = g_instance;
    wc.lpszClassName = kClassName;
    if (!RegisterClassExA(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    g_window = CreateWindowExA(0, kClassName, "", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, g_instance, nullptr);
    return g_window != nullptr;
}

void StopMainLoopQueue() {
    if (g_window) DestroyWindow(g_window);
    g_window = nullptr;
    UnregisterClassA(kClassName, g_instance);
    std::lock_guard lock(g_mutex);
    g_queue.clear();
    g_later.clear();
}

bool PostToMainLoopAfter(int milliseconds, std::function<void()> work) {
    if (!g_window || !work) return false;
    UINT_PTR id = 0;
    {
        std::lock_guard lock(g_mutex);
        id = g_nextTimer++;
        g_later[id] = std::move(work);
    }
    if (SetTimer(g_window, id, static_cast<UINT>(milliseconds > 0 ? milliseconds : 1), nullptr)) return true;
    std::lock_guard lock(g_mutex);
    g_later.erase(id);
    return false;
}

bool PostToMainLoop(std::function<void()> work) {
    if (!g_window || !work) return false;
    {
        std::lock_guard lock(g_mutex);
        g_queue.push_back(std::move(work));
    }
    if (PostMessageA(g_window, kRunMessage, 0, 0)) return true;
    std::lock_guard lock(g_mutex);
    g_queue.pop_back();
    return false;
}

bool HostIsModal(void* appWindow) {
    const HWND window = static_cast<HWND>(appWindow);
    return window && IsWindow(window) && !IsWindowEnabled(window);
}

} // namespace ipt::platform
