// Loaded into the test emulator: its windows are never put on the screen, so a run cannot disturb the developer.
#import <AppKit/AppKit.h>
#import <objc/runtime.h>

__attribute__((constructor)) static void keep_windows_away(void)
{
    IMP nothing = imp_implementationWithBlock(^(id window) {});

    for(NSString* name in @[ @"orderWindow:relativeTo:", @"orderFront:", @"orderFrontRegardless", @"makeKeyAndOrderFront:",
                             @"orderBack:", @"setIsVisible:" ])
    {
        Method method = class_getInstanceMethod([NSWindow class], NSSelectorFromString(name));
        method_setImplementation(method, nothing);
    }
}
