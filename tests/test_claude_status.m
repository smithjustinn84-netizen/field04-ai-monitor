// Run the native matcher against synthetic Claude accessibility trees, without any Mac permissions.
#import <AppKit/AppKit.h>
#include <assert.h>
#define FIELD04_STATUS_TEST
static id attribute(NSDictionary *node, NSString *key) {
    assert(![key isEqual:@"AXValue"] && ![key isEqual:@"AXURL"]);
    if ([key isEqual:@"AXTitle"] || [key isEqual:@"AXDescription"]) {
        assert([node[@"AXRole"] isEqual:@"AXButton"]);
        assert(!node[@"private"]);
    }
    return node[key];
}
#include "../macos/ClaudeStatus.m"

static NSDictionary *group(NSString *cls, NSArray *children) {
    return @{@"AXRole":@"AXGroup", @"AXDOMClassList":@[cls], @"AXChildren":children};
}
static NSDictionary *button(NSString *title, NSString *cls) {
    return @{@"AXRole":@"AXButton", @"AXDOMClassList":@[cls], @"AXTitle":title};
}
static char state(id node, int budget) {
    Scan s = { .deadline=CFAbsoluteTimeGetCurrent() + 1, .remaining=budget };
    if (working(node, &s, 0, Outside)) return Working;
    return s.recognized && !s.incomplete ? Quiet : Unknown;
}
int main(void) {
    @autoreleasepool {
        id stop = button(@"Stop", @"");
        id row = button(@"Example project, Running", @"sb-row-main");
        id idle = button(@"Running errands", @"sb-row-main");
        id playing = group(@"audio", @[stop]);
        id outside = @{@"AXRole":@"AXButton", @"private":@YES};
        id message = @{@"AXRole":@"AXStaticText", @"private":@YES};
        id input = @{@"AXRole":@"AXTextArea", @"private":@YES};
        id compose = group(@"cds-composer-trailing", @[group(@"", @[stop])]);
        id send = group(@"cds-composer-trailing", @[button(@"Send", @"")]);
        assert(state(group(@"", @[row, send]), 100) == Working);
        assert(state(group(@"", @[idle, playing, message, outside, send]), 100) == Quiet);
        assert(state(group(@"", @[idle, input, compose]), 100) == Working);
        assert(state(group(@"", @[idle, input, send]), 100) == Quiet);
        assert(state(group(@"rounded-composer", @[button(@"Stop response", @"")]), 10) == Working);
        assert(state(group(@"rounded-composer", @[stop]), 10) == Quiet);
        assert(state(group(@"cds-composer-trailing", @[button(@"Stop recording", @"")]), 10) == Quiet);
        assert(state(group(@"cds-composer-trailing", @[@{@"AXRole":@"AXButton", @"AXDescription":@"Stop",
                                                         @"AXEnabled":@NO}]), 10) == Quiet);
        assert(state(group(@"cds-composer-trailing", @[@{@"AXRole":@"AXButton", @"AXDescription":@"",
                                                         @"AXTitle":@"Stop"}]), 10) == Working);
        assert(state(group(@"", @[message, input, playing, outside]), 10) == Unknown);
        assert(state(group(@"", @[idle, row]), 2) == Unknown);
        NSMutableArray *names = [NSMutableArray array];
        Scan list = {.deadline = CFAbsoluteTimeGetCurrent() + 1, .remaining = 80, .labels = names};
        id second = button(@"Project two, Running", @"sb-row-main");
        id hidden = @{@"AXRole":@"AXButton", @"AXTitle":@"Hidden chat, Running", @"AXHidden":@YES,
                      @"AXDOMClassList":@[@"sb-row-main"]};
        assert(working(group(@"", @[row, idle, compose, input, message, hidden, outside, second]), &list, 0, Outside));
        assert(names.count == 2 && [names[0] isEqual:@"Example project"] && [names[1] isEqual:@"Project two"]);
        [names removeAllObjects];
        assert(working(group(@"", @[compose, input, message]), &list, 0, Outside));
        assert(!names.count);
        puts("Claude desktop controls, privacy and scan bounds passed");
    }
    return 0;
}
