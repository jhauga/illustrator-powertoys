// The clipboard on macOS: the general pasteboard. Not yet verified on a Mac.

#include "platform/Clipboard.h"

#import <AppKit/AppKit.h>

namespace ipt::platform {

bool SetClipboardText(const std::string& text) {
    @autoreleasepool {
        // Autoreleased, so right with or without ARC.
        NSString* string = [NSString stringWithCString:text.c_str() encoding:NSUTF8StringEncoding];
        if (!string) return false;
        NSPasteboard* board = [NSPasteboard generalPasteboard];
        [board clearContents];
        return [board setString:string forType:NSPasteboardTypeString] == YES;
    }
}

std::optional<std::string> ClipboardText() {
    @autoreleasepool {
        NSString* string = [[NSPasteboard generalPasteboard] stringForType:NSPasteboardTypeString];
        if (!string) return std::nullopt;
        const char* utf8 = [string UTF8String];
        return utf8 ? std::optional<std::string>(utf8) : std::nullopt;
    }
}

void Beep() { NSBeep(); }

} // namespace ipt::platform
