// Exerce les appels du pilote sur une planche AppKit privée, sans jamais
// demander la planche générale du bureau.
#import <AppKit/AppKit.h>
#include "core/Machine.hpp"
#include "gui/NfClipboard.hpp"
#include <cstdio>
#include <cstring>

int main() {
    @autoreleasepool {
        NSPasteboard* board = [NSPasteboard pasteboardWithUniqueName];
        if (!board || ![board setString:@"café\n" forType:NSPasteboardTypeString]) {
            std::fprintf(stderr, "Cannot open a private pasteboard\n");
            return 1;
        }
        auto machine = std::make_unique<Machine>();
        auto& nf = machine->nf;
        auto& bus = machine->bus;
        nf.enabled = true;
        connectNfPasteboard(nf, board);
        constexpr uint32_t sp = 0x3000, text = 0x4000;
        std::memcpy(&bus.ram[text], "CLIPBRD", 8);
        bus.write32(sp + 4, text);
        const auto id = nf.invoke(true, sp, false, 0);
        auto call = [&](uint32_t sub, uint32_t arg = 0, uint32_t len = 0) {
            bus.write32(sp + 4, id + sub);
            bus.write32(sp + 8, 1);
            bus.write32(sp + 12, arg);
            bus.write32(sp + 16, len);
            bus.write32(sp + 20, 0);
            return nf.invoke(false, sp, false, 0);
        };
        bool ok = id && call(1, 1) == 0 && call(3, text, 64) == 6 &&
                  std::memcmp(&bus.ram[text], "caf\202\r\n", 6) == 0 && !call(2);
        ok = ok && !call(1) && !call(2) &&
             [[board stringForType:NSPasteboardTypeString] isEqualToString:@""];
        std::memcpy(&bus.ram[text], "th\202\r\n", 5);
        ok = ok && !call(1) && call(4, text, 5) == 5 && !call(2) &&
             [[board stringForType:NSPasteboardTypeString] isEqualToString:@"thé\n"];
        [board releaseGlobally];
        std::fprintf(stderr, "[native clipboard] %s\n", ok ? "PASS" : "FAIL");
        return ok ? 0 : 1;
    }
}
