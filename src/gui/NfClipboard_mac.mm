#import <AppKit/AppKit.h>
#include "gui/NfClipboard.hpp"

void connectNfPasteboard(NatFeats& nf, NSPasteboard* board) {
    // Les rappels peuvent survivre à la boucle d'événements où ils sont posés.
    auto pasteboard = std::shared_ptr<NSPasteboard>([board retain], [](NSPasteboard* p) { [p release]; });
    nf.getText = [pasteboard]() -> std::string {
        @autoreleasepool {
            NSString* text = [pasteboard.get() stringForType:NSPasteboardTypeString];
            const char* bytes = [[text precomposedStringWithCanonicalMapping] UTF8String];
            return bytes ? bytes : "";
        }
    };
    nf.putText = [pasteboard](const std::string& text) {
        @autoreleasepool {
            NSString* value = [[[NSString alloc] initWithBytes:text.data() length:text.size()
                                  encoding:NSUTF8StringEncoding] autorelease];
            if (!value) return;
            [pasteboard.get() clearContents];
            [pasteboard.get() setString:value forType:NSPasteboardTypeString];
        }
    };
}

void connectNfClipboard(NatFeats& nf, GLFWwindow*) {
    @autoreleasepool {
        connectNfPasteboard(nf, [NSPasteboard generalPasteboard]);
    }
}
