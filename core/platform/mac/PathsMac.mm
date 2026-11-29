#include "platform/Paths.h"

#import <AppKit/AppKit.h>
#import <Foundation/Foundation.h>

#include <cstdlib>

namespace ipt::platform {
namespace {

std::string SearchPath(NSSearchPathDirectory directory) {
    @autoreleasepool {
        NSArray<NSString*>* paths = NSSearchPathForDirectoriesInDomains(directory, NSUserDomainMask, YES);
        return paths.count ? std::string(paths.firstObject.fileSystemRepresentation) : std::string();
    }
}

std::string Ensure(const std::string& path) {
    if (path.empty()) return {};
    @autoreleasepool {
        NSString* folder = [NSString stringWithUTF8String:path.c_str()];
        NSError* error = nil;
        const BOOL ok = [[NSFileManager defaultManager] createDirectoryAtPath:folder
                                                  withIntermediateDirectories:YES
                                                                   attributes:nil
                                                                        error:&error];
        return ok ? path : std::string();
    }
}

} // namespace

std::string SettingsDirectory() {
    const std::string base = SearchPath(NSLibraryDirectory);
    return base.empty() ? std::string() : Ensure(base + "/Application Support/illustrator-powertoys");
}

std::string LogsDirectory() {
    const std::string base = SearchPath(NSLibraryDirectory);
    return base.empty() ? std::string() : Ensure(base + "/Logs/illustrator-powertoys");
}

std::string DocumentsDirectory() { return SearchPath(NSDocumentDirectory); }

bool OpenFolder(const std::string& path) {
    @autoreleasepool {
        NSURL* url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()] isDirectory:YES];
        return [[NSWorkspace sharedWorkspace] openURL:url];
    }
}

std::string EnvironmentValue(const char* name) {
    const char* value = std::getenv(name);
    return value ? std::string(value) : std::string();
}

} // namespace ipt::platform
