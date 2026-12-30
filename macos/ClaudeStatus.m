// FIELD-04 Status. A separate Mac app keeps Accessibility permission out of Python.
// Only emit a one-byte observation. Never request a message, input value, URL or window title.
#import <AppKit/AppKit.h>
#import <ApplicationServices/ApplicationServices.h>
#include <signal.h>
#include <unistd.h>

enum { Working = 'W', Quiet = 'Q', Unknown = '?', Closed = 'C', Denied = 'D' };

#ifndef FIELD04_STATUS_TEST
static id attribute(id element, NSString *key) {
    CFTypeRef result = NULL;
    if (!element || CFGetTypeID((__bridge CFTypeRef)element) != AXUIElementGetTypeID()) return nil;
    AXError err = AXUIElementCopyAttributeValue((__bridge AXUIElementRef)element, (__bridge CFStringRef)key, &result);
    return err == kAXErrorSuccess ? CFBridgingRelease(result) : nil;
}
#endif

typedef struct {
    CFAbsoluteTime deadline;
    int remaining;
    BOOL recognized, web, incomplete;
} Scan;

enum { Outside, Composer, Actions };

// A bare "Stop" elsewhere could be audio, dictation or an unrelated tool.
static BOOL working(id node, Scan *scan, int depth, int area) {
    if (scan->remaining-- <= 0 || depth > 48 || CFAbsoluteTimeGetCurrent() > scan->deadline) {
        scan->incomplete = YES;
        return NO;
    }
    NSString *role = attribute(node, @"AXRole");
    if ([role isEqual:@"AXWebArea"]) scan->web = YES;
    if ([role isEqual:@"AXButton"]) {
        NSArray *classes = attribute(node, @"AXDOMClassList");
        BOOL sidebar = [classes containsObject:@"sb-row-main"];
        if (!sidebar && area == Outside) return NO;
        scan->recognized = YES;
        if ([attribute(node, @"AXEnabled") isEqual:@NO]) return NO;
        NSString *label = attribute(node, @"AXDescription");
        if (!label.length) label = attribute(node, @"AXTitle");
        // Only the suffix is a status. A title containing the word "running" isn't a signal.
        if (sidebar) return [label hasSuffix:@", Running"];
        return (area == Actions && [label isEqual:@"Stop"]) || [label isEqual:@"Stop response"] ||
               [label isEqual:@"Stop generating"] || [label isEqual:@"Stop streaming"];
    }
    if (!role || [role isEqual:@"AXStaticText"] || [role isEqual:@"AXTextArea"] ||
        [role isEqual:@"AXTextField"] || [role isEqual:@"AXImage"] || [role isEqual:@"AXLink"] ||
        [role isEqual:@"AXHeading"] || [role isEqual:@"AXMenuBar"] || [role isEqual:@"AXMenu"]) return NO;
    if (area != Actions && [role isEqual:@"AXGroup"]) {
        NSArray *classes = attribute(node, @"AXDOMClassList");
        if ([classes containsObject:@"cds-composer-trailing"]) area = Actions;
        else if ([classes containsObject:@"rounded-composer"] || [classes containsObject:@"shadow-composer"]) area = Composer;
        if (area != Outside) scan->recognized = YES;
    }
    NSArray *children = attribute(node, @"AXChildren");
    for (id child in children) {
        if (working(child, scan, depth + 1, area)) return YES;
        if (scan->incomplete) break;
    }
    return NO;
}

#ifndef FIELD04_STATUS_TEST
static char observe(void) {
    NSRunningApplication *claude = [NSRunningApplication runningApplicationsWithBundleIdentifier:
                                    @"com.anthropic.claudefordesktop"].firstObject;
    if (!claude || claude.terminated) return Closed;
    if (!AXIsProcessTrusted()) return Denied;
    id app = CFBridgingRelease(AXUIElementCreateApplication(claude.processIdentifier));
    Scan scan = { .deadline = CFAbsoluteTimeGetCurrent() + 0.45, .remaining = 2600 };
    // AXWindows can be empty for a full-screen Claude on another Space.
    NSMutableOrderedSet *windows = [NSMutableOrderedSet orderedSet];
    for (NSString *key in @[@"AXMainWindow", @"AXFocusedWindow"]) {
        id window = attribute(app, key);
        if (window) [windows addObject:window];
    }
    NSArray *others = attribute(app, @"AXWindows");
    if (others) [windows addObjectsFromArray:others];
    for (id window in windows) {
        if (working(window, &scan, 0, Outside)) return Working;
        if (scan.incomplete) return Unknown;
    }
    // Electron may leave its web view out until an accessibility client requests it.
    // This is a per-process request for Claude's tree, never a system setting.
    static pid_t requested;
    if (!scan.web && windows.count && requested != claude.processIdentifier &&
        [attribute(app, @"AXManualAccessibility") isEqual:@NO]) {
        if (AXUIElementSetAttributeValue((__bridge AXUIElementRef)app, CFSTR("AXManualAccessibility"),
                                         kCFBooleanTrue) == kAXErrorSuccess) requested = claude.processIdentifier;
    }
    return scan.recognized ? Quiet : Unknown;
}

int main(int argc, const char *argv[]) {
    @autoreleasepool {
        if (argc == 2 && !strcmp(argv[1], "--request")) {
            AXIsProcessTrustedWithOptions((__bridge CFDictionaryRef)@{(__bridge NSString *)kAXTrustedCheckOptionPrompt: @YES});
            return 0;
        }
        // The bridge opens a private output channel through Launch Services. Exit on bridge shutdown.
        BOOL watch = argc == 2 && !strcmp(argv[1], "--watch");
        if (!watch && !(argc == 2 && !strcmp(argv[1], "--once"))) return 0;
        AXUIElementRef system = AXUIElementCreateSystemWide();
        AXUIElementSetMessagingTimeout(system, 0.10);
        CFRelease(system);
        signal(SIGPIPE, SIG_IGN);
        do {
            @autoreleasepool {
                char state = observe();
                if (write(STDOUT_FILENO, &state, 1) != 1 || !watch) break;
                // Let AppKit update its list of running applications between observations.
                [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:2]];
            }
        } while (watch);
    }
    return 0;
}
#endif
