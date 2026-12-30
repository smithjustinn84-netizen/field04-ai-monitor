// FIELD-04 Status. A separate Mac app keeps Accessibility permission out of Python.
// Default to one byte. Only an explicit request on the bridge PTY includes running
// sidebar labels. Never request a message, input value, URL or window title.
#import <AppKit/AppKit.h>
#import <ApplicationServices/ApplicationServices.h>
#include <signal.h>
#include <poll.h>
#include <sys/stat.h>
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
    __unsafe_unretained NSMutableArray<NSString *> *labels;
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
        if (sidebar) {
            NSString *suffix = @", Running";
            if (![label hasSuffix:suffix] || [attribute(node, @"AXHidden") isEqual:@YES]) return NO;
            if (scan->labels && scan->labels.count < 48) {
                NSString *title = [[label substringToIndex:label.length - suffix.length]
                                   stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
                if (title.length && [title lengthOfBytesUsingEncoding:NSUTF8StringEncoding] <= 512)
                    [scan->labels addObject:title];
            }
            return YES;
        }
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
    BOOL found = NO;
    for (id child in children) {
        if (working(child, scan, depth + 1, area)) {
            if (!scan->labels) return YES;
            found = YES;
        }
        if (scan->incomplete) break;
    }
    return found;
}

#ifndef FIELD04_STATUS_TEST
static char observe(NSMutableArray *labels) {
    NSRunningApplication *claude = [NSRunningApplication runningApplicationsWithBundleIdentifier:
                                    @"com.anthropic.claudefordesktop"].firstObject;
    if (!claude || claude.terminated) return Closed;
    if (!AXIsProcessTrusted()) return Denied;
    id app = CFBridgingRelease(AXUIElementCreateApplication(claude.processIdentifier));
    Scan scan = { .deadline = CFAbsoluteTimeGetCurrent() + 0.45, .remaining = 2600, .labels = labels };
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

// Accept one request only on the same private, owner-only terminal used for output.
static BOOL requested(void) {
    struct stat in, out;
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO) || fstat(STDIN_FILENO, &in) ||
        fstat(STDOUT_FILENO, &out) || in.st_rdev != out.st_rdev || in.st_uid != getuid() ||
        (in.st_mode & 0077)) return NO;
    struct pollfd fd = { .fd = STDIN_FILENO, .events = POLLIN };
    char command = 0;
    return poll(&fd, 1, 0) > 0 && (fd.revents & POLLIN) && read(STDIN_FILENO, &command, 1) == 1 && command == 'L';
}

static BOOL report(char state, NSArray *labels) {
    if (!labels) return write(STDOUT_FILENO, &state, 1) == 1;
    NSArray *reply = @[[NSString stringWithFormat:@"%c", state], state == Working ? labels : @[]];
    NSData *bytes = [NSJSONSerialization dataWithJSONObject:reply options:0 error:nil];
    if (!bytes || bytes.length > 32000) return write(STDOUT_FILENO, &state, 1) == 1;
    size_t sent = 0;
    while (sent < bytes.length) {
        ssize_t n = write(STDOUT_FILENO, (const char *)bytes.bytes + sent, bytes.length - sent);
        if (n <= 0) return NO;
        sent += n;
    }
    return write(STDOUT_FILENO, "\n", 1) == 1;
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
                NSMutableArray *labels = watch && requested() ? [NSMutableArray array] : nil;
                char state = observe(labels);
                if (!report(state, labels) || !watch) break;
                // Let AppKit update its list of running applications between observations.
                [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:2]];
            }
        } while (watch);
    }
    return 0;
}
#endif
