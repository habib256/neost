#include "core/NfArgs.hpp"
#include "core/NfVdi.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <initializer_list>

int testNfVdi() {
    std::array<uint8_t, 4096> ram{};
    const auto valid = [&](uint32_t address, size_t count) {
        return address <= ram.size() && count <= ram.size() - address;
    };
    NfArgs args{
        [&](uint32_t address, void* dst, size_t count) {
            if (!valid(address, count)) return false;
            std::memcpy(dst, ram.data() + address, count);
            return true;
        },
        [&](uint32_t address, const void* src, size_t count) {
            if (!valid(address, count)) return false;
            std::memcpy(ram.data() + address, src, count);
            return true;
        },
        32
    };
    const auto put = [&](unsigned address, uint32_t value, unsigned count = 4) {
        for (unsigned i = 0; i < count; ++i)
            ram[address + count - 1 - i] = static_cast<uint8_t>(value >> (i * 8));
    };
    NfVdi vdi;
    const auto call = [&](uint32_t sub, std::initializer_list<uint32_t> values = {}) {
        std::fill_n(ram.begin() + args.base, 48, 0);
        unsigned addr = args.base;
        for (const auto value : values) {
            put(addr, value);
            addr += 4;
        }
        args.fault = false;
        return vdi.call(sub, args);
    };
    const auto get = [&](uint32_t x, uint32_t y, uint32_t mfdb = 0) {
        return uint32_t(call(1, {0, mfdb, x, y}));
    };

    int checks = 0, failures = 0;
    const auto check = [&](bool ok, const char* message) {
        ++checks;
        if (!ok) {
            ++failures;
            std::printf("[nfvdi] FAIL %s\n", message);
        }
    };

    check(call(0) == 0x14000960 && call(11) == 0 && call(20) == -32, "ARAnyM version and virtual framebuffer");
    check(call(15) == 1 && !vdi.active(), "open before mode selection");
    check(call(12, {100, 80, 32}) == 0 && vdi.active(), "active virtual screen");
    check(call(13) == 100 && call(14) == 80 && call(17) == 32, "virtual screen geometry");
    check(call(12, {65536, 65536, 32}) == -39 && vdi.width() == 100, "oversized mode preserves surface");

    check(call(2, {0, 0, 3, 5, 0x00112233}) == 1 && get(3, 5) == 0x00112233,
          "screen pixel in native format");
    check(vdi.pixels()[503] == 0xff112233, "screen pixel in ARGB");
    check(call(2, {0, 0, uint32_t(-1), 0, 0x765432}) == 1 && get(0, 0) == 0, "negative screen coordinates");
    check(call(2, {1, 0, 0, 0, 0x765432}) == 0 && get(0, 0) == 0, "pixel table fallback");

    // Station virtuelle, station réelle, puis MFDB écran d'adresse nulle.
    constexpr unsigned vwk = 128, wk = 160, pattern = 256, clip = 288, points = 320;
    put(vwk, wk);
    put(wk + 4, 1, 2);
    put(wk + 24, 0);
    for (unsigned i = 0; i < 16; ++i) put(pattern + i * 2, 1, 2);
    check(call(5, {vwk, uint32_t(-1), 0, 3, 2, pattern, 0xf0f0f0, 0xa0a0a0, 1}) == 1 &&
          get(0, 0) == 0xf0f0f0 && get(1, 1) == 0xa0a0a0, "patterned and clipped VDI fill");
    for (unsigned i = 0; i < 16; ++i) put(pattern + i * 2, 0xffff, 2);
    put(clip, 3); put(clip + 4, 3); put(clip + 8, 8); put(clip + 12, 8);
    check(call(7, {vwk, 0, 0, 10, 10, 0xffff, 0xff0000, 0, 1, clip}) == 1 &&
          get(2, 2) == 0 && get(3, 3) == 0xff0000 && get(8, 8) == 0xff0000 &&
          get(9, 9) == 0, "clipped diagonal line");
    put(points, 3, 2); put(points + 2, 3, 2);
    put(points + 4, 8, 2); put(points + 6, 3, 2);
    put(points + 8, 6, 2); put(points + 10, 8, 2);
    check(call(8, {vwk, points, 3, 0, 0, pattern, 0x0000ff, 0, 1, 0, clip}) == 1 &&
          get(6, 5) == 0x0000ff && get(3, 7) == 0, "polygon scan conversion");

    constexpr unsigned mfdb = 400, bitmap = 512;
    const auto defineBitmap = [&](unsigned w, unsigned h, unsigned flags, unsigned depth) {
        put(mfdb, bitmap);
        put(mfdb + 4, w, 2); put(mfdb + 6, h, 2); put(mfdb + 8, (w + 15) / 16, 2);
        put(mfdb + 10, flags, 2); put(mfdb + 12, depth, 2);
    };
    defineBitmap(16, 2, 0, 32);
    put(bitmap + 4, 0x00aabbcc);
    check(call(6, {0, mfdb, 1, 0, 0, 2, 0, 1, 1, 3}) == 1 && get(2, 0) == 0x00aabbcc,
          "big-endian MFDB to screen");
    check(call(6, {0, 0, 1, 0, 0, 2, 0, 2, 1, 3}) == 1 &&
          get(2, 0) == 0xa0a0a0 && get(3, 0) == 0x00aabbcc, "overlapping screen blit");
    check(call(6, {0, 0, 3, 0, mfdb, 1, 1, 1, 1, 3}) == 1 && get(1, 1, mfdb) == 0x00aabbcc &&
          ram[bitmap + 68] == 0 && ram[bitmap + 69] == 0xaa, "big-endian screen to MFDB");
    defineBitmap(8, 2, 0x1000, 1);
    put(bitmap, 0x8080, 2);
    check(call(4, {0, mfdb, 0, 0, 0, 20, 7, 2, 2, 1, 0x123456, 0xabcdef}) == 1 &&
          get(20, 7) == 0x123456 && get(21, 7) == 0xabcdef && get(20, 8) == 0x123456,
          "monochrome glyph expansion with byte stride");
    defineBitmap(5, 2, 0x100, 8);
    put(mfdb + 8, 3, 2); // Trois mots pour cinq niveaux de gris.
    ram[bitmap] = 128;
    ram[bitmap + 6] = 64;
    check(call(4, {0, mfdb, 0, 0, 0, 20, 9, 1, 2, 1, 0xffffff, 0}) == 1 &&
          get(20, 9) == 0x808080 && get(20, 10) == 0x404040, "alpha glyph expansion with word stride");

    constexpr unsigned cursorMask = 768, cursorShape = 800;
    put(cursorMask, 0x8000, 2); put(cursorShape, 0x8000, 2);
    check(call(3, {0, 0, 0, cursorMask, cursorShape, 0, 0, 0x222222, 0x444444}) == 1 &&
          call(3, {0, 3, 5, 3}) == 1 && vdi.pixels()[503] == 0xff222222 &&
          get(3, 5) == 0x00112233, "cursor overlays presentation only");
    check(call(3, {0, 3, 5, 2}) == 1 && vdi.pixels()[503] == 0xff112233, "cursor hide restores display");

    check(call(12, {64, 64, 16}) == 0 && call(9, {0, 1000, 1000, 0, 900}) == -32 &&
          ram[902] == 0xff && ram[903] == 0xe0, "RGB565 hardware color");
    check(call(2, {0, 0, 0, 0, 0x07e0}) == 1 && vdi.pixels()[0] == 0xff00ff00,
          "RGB565 display conversion");
    check(call(12, {64, 64, 8}) == 0 && call(10, {2, 1000, 0, 0}) == -32 &&
          call(2, {0, 0, 0, 0, 1}) == 1 && vdi.pixels()[0] == 0xffff0000, "indexed VDI color");
    check(call(10, {2, 0, 0, 1000}) == -32 && vdi.pixels()[0] == 0xff0000ff, "palette update recolors old pixels");

    check(call(2, {0, UINT32_MAX - 2, 0, 0, 1}) == 0 && args.fault &&
          get(0, 0) == 1, "reject wrapped MFDB address without a screen write");
    check(call(18, {0}) == 0 && call(18, {900}) == 1 && ram[902] == 0 && ram[903] == 0,
          "no host input events");
    check(call(19) == 0, "guest text fallback");
    check(call(16) == 1 && !vdi.active(), "close releases the display");
    vdi.reset();
    check(!vdi.active() && vdi.width() == 0 && vdi.pixels().empty(), "reset clears the virtual surface");

    std::printf("[nfvdi] %d checks, %d FAIL\n", checks, failures);
    return failures;
}
