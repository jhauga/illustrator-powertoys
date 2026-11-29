// The input hook on macOS: a local event monitor, in-process, so it needs no
// Accessibility permission. A scroll event is copied, its line or point
// fields scaled, and the copy returned in its place. Momentum keeps the
// factor its gesture began with (the module decides that by the phase).
// Not yet verified on a Mac, and macOS has no window rules yet, so
// every window is Other until the S1 probe has run there.

#include "platform/InputHook.h"

#import <AppKit/AppKit.h>
#include <ApplicationServices/ApplicationServices.h>

#include <cmath>

namespace ipt::platform {
namespace {

id g_monitor = nil;
InputSink g_sink;
const WindowRules* g_rules = nullptr;

unsigned Modifiers(NSEventModifierFlags flags) {
    unsigned mods = 0;
    if (flags & NSEventModifierFlagControl) mods |= kModCtrl;
    if (flags & NSEventModifierFlagShift) mods |= kModShift;
    if (flags & NSEventModifierFlagOption) mods |= kModAlt;
    if (flags & NSEventModifierFlagCommand) mods |= kModCmd;
    return mods;
}

WheelPhase Phase(NSEvent* e) {
    if (e.momentumPhase & NSEventPhaseEnded) return WheelPhase::MomentumEnded;
    if (e.momentumPhase != NSEventPhaseNone) return WheelPhase::Momentum;
    if (e.phase & NSEventPhaseBegan) return WheelPhase::Began;
    if (e.phase & (NSEventPhaseEnded | NSEventPhaseCancelled)) return WheelPhase::Ended;
    if (e.phase != NSEventPhaseNone) return WheelPhase::Changed;
    return WheelPhase::None;
}

void Scale(CGEventRef copy, CGEventField integer, CGEventField fixed, double factor) {
    const int64_t i = CGEventGetIntegerValueField(copy, integer);
    CGEventSetIntegerValueField(copy, integer, static_cast<int64_t>(std::llround(static_cast<double>(i) * factor)));
    const double f = CGEventGetDoubleValueField(copy, fixed);
    CGEventSetDoubleValueField(copy, fixed, f * factor);
}

NSEvent* OnScroll(NSEvent* event) {
    const WheelTimer timed;
    const bool horizontal = std::fabs(event.scrollingDeltaX) > std::fabs(event.scrollingDeltaY);
    WheelEvent e;
    e.horizontal = horizontal;
    e.delta = horizontal ? event.scrollingDeltaX : event.scrollingDeltaY;
    e.precise = event.hasPreciseScrollingDeltas;
    e.lines = e.precise ? e.delta / 10.0 : e.delta; // about ten points a line
    e.modifiers = Modifiers(event.modifierFlags);
    e.window = WindowKind::Other;
    e.seconds = event.timestamp;
    e.phase = Phase(event);
    const WheelResult r = g_sink.wheel(g_sink.context, e);
    if (r.factor == 1.0 && r.removeModifiers == 0) {
        if (g_sink.applied) g_sink.applied(g_sink.context, e, r, e.delta);
        return event;
    }
    CGEventRef copy = CGEventCreateCopy(event.CGEvent);
    if (!copy) return event;
    if (r.factor != 1.0) {
        if (e.precise) {
            Scale(copy, kCGScrollWheelEventPointDeltaAxis1, kCGScrollWheelEventFixedPtDeltaAxis1, r.factor);
            Scale(copy, kCGScrollWheelEventPointDeltaAxis2, kCGScrollWheelEventFixedPtDeltaAxis2, r.factor);
        } else {
            Scale(copy, kCGScrollWheelEventDeltaAxis1, kCGScrollWheelEventFixedPtDeltaAxis1, r.factor);
            Scale(copy, kCGScrollWheelEventDeltaAxis2, kCGScrollWheelEventFixedPtDeltaAxis2, r.factor);
        }
    }
    if (r.removeModifiers) {
        CGEventFlags flags = CGEventGetFlags(copy);
        if (r.removeModifiers & kModCtrl) flags &= ~kCGEventFlagMaskControl;
        if (r.removeModifiers & kModShift) flags &= ~kCGEventFlagMaskShift;
        if (r.removeModifiers & kModAlt) flags &= ~kCGEventFlagMaskAlternate;
        if (r.removeModifiers & kModCmd) flags &= ~kCGEventFlagMaskCommand;
        CGEventSetFlags(copy, flags);
    }
    NSEvent* out = [NSEvent eventWithCGEvent:copy];
    CFRelease(copy);
    if (g_sink.applied) g_sink.applied(g_sink.context, e, r, e.delta * r.factor);
    return out ? out : event;
}

void OnPointer(NSEvent* event) {
    if (!g_sink.pointer) return;
    PointerEvent e;
    e.button = event.type == NSEventTypeRightMouseDown ? 1 : event.type == NSEventTypeOtherMouseDown ? 2 : 0;
    const NSPoint p = [NSEvent mouseLocation];
    e.x = static_cast<int>(p.x);
    e.y = static_cast<int>(p.y);
    e.modifiers = Modifiers(event.modifierFlags);
    e.window = WindowKind::Other;
    e.seconds = event.timestamp;
    g_sink.pointer(g_sink.context, e);
}

} // namespace

bool StartInputHook(const InputSink& sink, const WindowRules* rules) {
    if (g_monitor) return true;
    g_sink = sink;
    g_rules = rules;
    const NSEventMask mask =
        NSEventMaskScrollWheel | NSEventMaskLeftMouseDown | NSEventMaskRightMouseDown | NSEventMaskOtherMouseDown;
    g_monitor = [NSEvent addLocalMonitorForEventsMatchingMask:mask
                                                      handler:^NSEvent*(NSEvent* event) {
                                                          if (!g_sink.wheel) return event;
                                                          if (event.type == NSEventTypeScrollWheel) return OnScroll(event);
                                                          OnPointer(event);
                                                          return event;
                                                      }];
    return g_monitor != nil;
}

void StopInputHook() {
    if (g_monitor) [NSEvent removeMonitor:g_monitor];
    g_monitor = nil;
    g_sink = InputSink{};
}

bool InputHookRunning() { return g_monitor != nil; }

bool PostTestWheel(WindowKind, int, bool, unsigned, std::string& error) {
    error = "test wheel events are posted on Windows only";
    return false;
}

} // namespace ipt::platform
