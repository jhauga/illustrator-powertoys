// PowerToys' own HTML windows on macOS: NSWindows of this application, told
// apart by their title. Written from S2's notes (orderOut: and
// makeKeyAndOrderFront:) and not yet run on a Mac.

#include "platform/OwnWindows.h"

#import <Cocoa/Cocoa.h>

namespace ipt::platform {
namespace {

NSWindow* Find(const std::string& title) {
    NSString* wanted = [NSString stringWithUTF8String:title.c_str()];
    for (NSWindow* window in [NSApp windows]) {
        if ([[window title] isEqualToString:wanted]) return window;
    }
    return nil;
}

} // namespace

bool ShowOwnWindow(const std::string& title, bool show, void* appWindow) {
    NSWindow* window = Find(title);
    if (!window) return false;
    if (!show) {
        [window orderOut:nil];
        return true;
    }
    NSWindow* app = (__bridge NSWindow*)appWindow;
    if (app) {
        const NSRect frame = [app frame];
        const NSRect own = [window frame];
        const CGFloat x = NSMinX(frame) + MAX(0, (NSWidth(frame) - NSWidth(own)) / 2);
        const CGFloat top = NSMaxY(frame) - MAX(48, NSHeight(frame) / 8);
        [window setFrameTopLeftPoint:NSMakePoint(x, top)];
    }
    [window makeKeyAndOrderFront:nil];
    return true;
}

// Not known on a Mac yet: the page asks, and keeps its own focus.
bool FocusPageAt(int, int, int, int) { return false; }

bool OwnWindowOpen(const std::string& title) { return Find(title) != nil; }

bool OwnWindowVisible(const std::string& title) {
    NSWindow* window = Find(title);
    return window && [window isVisible];
}

} // namespace ipt::platform
