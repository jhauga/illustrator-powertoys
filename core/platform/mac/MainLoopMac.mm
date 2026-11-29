// The main-loop queue on macOS: blocks on the main dispatch queue, which the
// application's run loop drains between events. Not yet verified on a Mac.

#include "platform/MainLoop.h"

#import <AppKit/AppKit.h>
#include <dispatch/dispatch.h>

#include <atomic>
#include <memory>

namespace ipt::platform {
namespace {
std::atomic<bool> g_running{ false };
std::atomic<unsigned> g_generation{ 0 };

struct Posted {
    unsigned generation;
    std::function<void()> work;
};
} // namespace

bool StartMainLoopQueue() {
    g_running = true;
    return true;
}

void StopMainLoopQueue() {
    g_running = false;
    ++g_generation; // blocks already queued find themselves stale
}

bool PostToMainLoop(std::function<void()> work) {
    if (!g_running || !work) return false;
    auto* posted = new Posted{ g_generation.load(), std::move(work) };
    dispatch_async_f(dispatch_get_main_queue(), posted, [](void* context) {
        std::unique_ptr<Posted> item(static_cast<Posted*>(context));
        if (!g_running || item->generation != g_generation.load()) return;
        try {
            item->work();
        } catch (...) {
        }
    });
    return true;
}

bool PostToMainLoopAfter(int milliseconds, std::function<void()> work) {
    if (!g_running || !work) return false;
    auto* posted = new Posted{ g_generation.load(), std::move(work) };
    dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, static_cast<int64_t>(milliseconds) * NSEC_PER_MSEC),
                     dispatch_get_main_queue(), posted, [](void* context) {
                         std::unique_ptr<Posted> item(static_cast<Posted*>(context));
                         if (!g_running || item->generation != g_generation.load()) return;
                         try {
                             item->work();
                         } catch (...) {
                         }
                     });
    return true;
}

bool HostIsModal(void*) { return [NSApp modalWindow] != nil; }

} // namespace ipt::platform
