// Spike S1 on macOS: a local event monitor, in-process, so no Accessibility
// permission is asked for. Unverified until a Mac is available.

#include "InputProbe.h"

#import <AppKit/AppKit.h>

#include <deque>
#include <mutex>
#include <string>

namespace spike_input {
namespace {

using ipt::Json;

id gMonitor = nil;
std::mutex gMutex;
std::vector<Json> gQueue;
std::deque<Json> gRecent;

std::string Str(NSString* s) { return s ? std::string(s.UTF8String) : std::string(); }

// The view hitTest: finds under the pointer, and its superviews.
Json ViewChain(NSWindow* window, NSPoint inWindow) {
    Json chain = Json::array();
    NSView* view = [window.contentView.superview hitTest:inWindow] ?: [window.contentView hitTest:inWindow];
    for (int depth = 0; view && depth < 24; ++depth, view = view.superview) {
        chain.push_back(Json{ { "class", Str(NSStringFromClass([view class])) },
                              { "identifier", Str(view.accessibilityIdentifier) },
                              { "label", Str(view.accessibilityLabel) },
                              { "role", Str(view.accessibilityRole) } });
    }
    return chain;
}

void Record(NSEvent* event) {
    NSWindow* window = event.window;
    const bool wheel = event.type == NSEventTypeScrollWheel;
    Json record{ { "event", wheel ? "wheel" : (event.type == NSEventTypeRightMouseDown ? "rightDown" : "leftDown") },
                 { "window", Json{ { "class", Str(NSStringFromClass([window class])) }, { "title", Str(window.title) },
                                   { "number", static_cast<long>(window.windowNumber) } } },
                 { "views", window ? ViewChain(window, event.locationInWindow) : Json::array() } };
    if (wheel) {
        record["deltaY"] = event.scrollingDeltaY;
        record["deltaX"] = event.scrollingDeltaX;
        record["precise"] = static_cast<bool>(event.hasPreciseScrollingDeltas);
        record["phase"] = static_cast<long>(event.phase);
        record["momentum"] = static_cast<long>(event.momentumPhase);
    }
    std::lock_guard lock(gMutex);
    if (gQueue.size() < 20000) gQueue.push_back(record);
    if (!wheel) {
        gRecent.push_back(record);
        while (gRecent.size() > 32) gRecent.pop_front();
    }
}

} // namespace

bool Start() {
    if (gMonitor) return true;
    const NSEventMask mask = NSEventMaskScrollWheel | NSEventMaskLeftMouseDown | NSEventMaskRightMouseDown;
    gMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:mask
                                                     handler:^NSEvent*(NSEvent* event) {
                                                         Record(event);
                                                         return event;
                                                     }];
    return gMonitor != nil;
}

void Stop() {
    if (gMonitor) [NSEvent removeMonitor:gMonitor];
    gMonitor = nil;
}

bool Running() { return gMonitor != nil; }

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
    std::vector<std::string> held;
    const NSEventModifierFlags flags = [NSEvent modifierFlags];
    if (flags & NSEventModifierFlagCommand) held.push_back("Cmd");
    if (flags & NSEventModifierFlagControl) held.push_back("Ctrl");
    if (flags & NSEventModifierFlagOption) held.push_back("Alt");
    if (flags & NSEventModifierFlagShift) held.push_back("Shift");
    return held;
}

} // namespace spike_input
