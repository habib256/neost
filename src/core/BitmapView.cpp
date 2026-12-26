// =============================================================================
//  BitmapView.cpp — cf. BitmapView.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/BitmapView.hpp"

#include "core/Shifter.hpp"
#include "core/Bus.hpp"
#include "core/Videl.hpp"

namespace neost {

BitmapLayout ttBitmapLayout(unsigned resolution) {
    // [B] Atari TT030 Hardware Reference Manual, juin 1990, §III.8.1–2 et V.
    static constexpr BitmapLayout layouts[] = {
        {4, 160, 200}, {2, 160, 200}, {1, 80, 400}, {0, 0, 0},
        {4, 320, 480}, {0, 0, 0}, {1, 160, 960}, {8, 320, 480}
    };
    return layouts[resolution & 7];
}

BitmapLayout screenBitmapLayout(const Bus& bus, const Shifter& shifter) {
    if (bus.machine == MachineType::Tt) return ttBitmapLayout(bus.ttVideoMode() >> 8);
    if (shifter.mode == Shifter::Mode::High) return {1, 80 + 2 * shifter.lineWidth, 400};
    const int planes = shifter.mode == Shifter::Mode::Medium ? 2 : 4;
    return {planes, 160 + 2 * shifter.lineWidth, 200};
}

void ttBitmapPalette(const Bus& bus, unsigned resolution, int planes, uint32_t* out) {
    const uint16_t mode = bus.ttVideoMode();
    const bool mono = resolution == 6 && planes == 1;
    const bool duochrome = resolution == 2 && planes == 1;
    const unsigned bank = planes == 8 ? 0u : (mode & 15u) * 16u;
    // [B] Manuel Atari §III.8.1 : 254/255 en duochrome, inversion par D1 de Reg0.
    // [D] Hatari video.c:4748–4774 @ 36a8acf0 lit D1 de l'entrée TT physique 0.
    const unsigned invert = duochrome ? ((bus.ttVideoPalette(0) >> 1) & 1) : 0;
    for (unsigned i = 0; i < (1u << planes); ++i) {
        // [D] Hatari video.c:4793–4797 @ 36a8acf0 : polarité de la sortie ECL.
        if (mono) {
            out[i] = i ? 0xFF000000u : 0xFFFFFFFFu;
            continue;
        }
        const unsigned index = duochrome ? 254 + (i ^ invert) : bank + i;
        const uint16_t rgb = bus.ttVideoPalette(uint8_t(index));
        // [B] Manuel Atari §III.8.1 : les deux DAC G/B pilotent les trois canons.
        if (mode & 0x1000) out[i] = 0xFF000000u | (rgb & 255) * 0x010101u;
        else out[i] = 0xFF000000u | (((rgb >> 8) & 15) * 17u << 16) |
                      (((rgb >> 4) & 15) * 17u << 8) | ((rgb & 15) * 17u);
    }
}

BitmapLayout videlBitmapLayout(const Videl& videl) {
    BitmapLayout l;
    l.planes = bitmapPlanes(videl.bpp());
    const int words = (videl.reg16(0x10) & 0x3FF) + (videl.reg16(0x0E) & 0x1FF);
    l.strideBytes = 2 * words;
    l.height = videl.layout().ysize;
    return l;
}

void videlBitmapPalette(const Videl& videl, int planes, uint32_t* out) {
    planes = bitmapPlanes(planes);
    if (planes > 8) return;
    const int colors = 1 << planes;
    const uint16_t spshift = videl.reg16(0x66);
    if (videl.monitor() == Videl::Monitor::Mono && planes == 1) {
        const bool inv = (videl.reg16(0x40) & 1) == 0;   // même bit que Videl::renderFrame
        out[0] = inv ? 0xFF000000u : 0xFFFFFFFFu;
        out[1] = inv ? 0xFFFFFFFFu : 0xFF000000u;
        return;
    }
    if (videl.stCompatible() && planes <= 4) {
        for (int i = 0; i < colors; ++i) out[i] = Shifter::stColorToArgb(videl.reg16(0x40 + 2u * unsigned(i)));
        return;
    }
    // Palette Falcon : R, G, (vide), B sur six bits hauts, étendus comme Videl::falconArgb.
    const unsigned first = (planes == 4 && !videl.stCompatible()) ? (spshift & 15u) * 16u : 0u;
    auto ex = [](uint8_t c) -> uint32_t { return uint32_t(c | (c >> 6)); };
    for (int i = 0; i < colors; ++i) {
        const unsigned at = ((first + unsigned(i)) & 0xFFu) * 4u;
        out[i] = 0xFF000000u | (ex(videl.falconPaletteByte(at)) << 16) |
                 (ex(videl.falconPaletteByte(at + 1)) << 8) | ex(videl.falconPaletteByte(at + 3));
    }
}

int bitmapPlanes(int planes) {
    return (planes == 1 || planes == 2 || planes == 8 || planes == 16) ? planes : 4;
}

int bitmapWidthPx(const BitmapLayout& l) {
    if (l.strideBytes <= 0) return 0;
    if (bitmapPlanes(l.planes) == 16) return l.strideBytes / 2;
    const int groupBytes = 2 * bitmapPlanes(l.planes);
    return (l.strideBytes / groupBytes) * 16;
}

std::size_t bitmapBytes(const BitmapLayout& l) {
    if (l.strideBytes <= 0 || l.height <= 0) return 0;
    return static_cast<std::size_t>(l.strideBytes) * static_cast<std::size_t>(l.height);
}

void bitmapGrayPalette(int planes, uint32_t* out) {
    if (bitmapPlanes(planes) > 8) return;                  // 16 bits : pas de palette
    const int colors = 1 << bitmapPlanes(planes);
    for (int i = 0; i < colors; ++i)
        out[i] = 0xFF000000u | uint32_t(i * 255 / (colors - 1)) * 0x010101u;
}

void bitmapPalette(const uint16_t stPal[16], int planes, bool mono, bool gray,
                   uint32_t out[16]) {
    planes = planes >= 8 ? 4 : bitmapPlanes(planes);
    if (gray) {
        bitmapGrayPalette(planes, out);
        for (int i = 1 << planes; i < 16; ++i) out[i] = 0xFFFFFFFFu;
        return;
    }
    if (mono && planes == 1) {
        // Moniteur monochrome : seule la polarité vient du registre 0, comme
        // Shifter::renderLine : bit 0 seul ([B] HW Spec 1986 p. PDF 10 et 29).
        const bool inv = (stPal[0] & 1) == 0;
        const uint32_t white = 0xFFFFFFFFu, black = 0xFF000000u;
        for (int i = 0; i < 16; ++i) out[i] = ((i & 1) ^ (inv ? 1 : 0)) ? black : white;
        return;
    }
    // Couleur : les registres 0..2^plans-1, comme le Shifter les applique (moyenne
    // résolution = registres 0-3, haute sur moniteur couleur = registres 0-1).
    for (int i = 0; i < 16; ++i) out[i] = Shifter::stColorToArgb(stPal[i]);
}

uint16_t bitmapPixelIndex(const uint8_t* row, int planes, int x) {
    planes = bitmapPlanes(planes);
    if (planes == 16) return uint16_t((row[2 * x] << 8) | row[2 * x + 1]);
    const uint8_t* g = row + (x >> 4) * 2 * planes;
    const int bit = 15 - (x & 15);
    uint8_t idx = 0;
    for (int p = 0; p < planes; ++p) {
        const unsigned w = (unsigned(g[2 * p]) << 8) | g[2 * p + 1];   // big-endian
        idx |= uint8_t(((w >> bit) & 1u) << p);
    }
    return idx;
}

void decodeBitmap(const BitmapLayout& l, const uint8_t* src, const uint8_t* valid,
                  const uint32_t* pal, uint32_t voidColor, uint32_t* out, bool sampleHold) {
    const int planes = bitmapPlanes(l.planes);
    const int w = bitmapWidthPx(l);
    if (planes == 16) {
        // [B] Falcon030 Toolkit v1.1, Video.1 : RRRRRGGGGGGBBBBB, grand-boutiste. Le mode
        // overlay (bit X du vert) n'est pas distingué : la vue montre la mémoire.
        for (int y = 0; y < l.height; ++y) {
            const std::size_t rowOff = static_cast<std::size_t>(y) * static_cast<std::size_t>(l.strideBytes);
            uint32_t* dst = out + static_cast<std::size_t>(y) * static_cast<std::size_t>(w);
            for (int x = 0; x < w; ++x) {
                const std::size_t o = rowOff + 2u * static_cast<std::size_t>(x);
                if (valid && !(valid[o] && valid[o + 1])) { dst[x] = voidColor; continue; }
                const unsigned p = (unsigned(src[o]) << 8) | src[o + 1];
                const unsigned r = p >> 11, g = (p >> 5) & 63, b = p & 31;
                dst[x] = 0xFF000000u | (((r << 3) | (r >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) |
                         (b << 3) | (b >> 2);
            }
        }
        return;
    }
    const int groupBytes = 2 * planes;
    for (int y = 0; y < l.height; ++y) {
        const std::size_t rowOff = static_cast<std::size_t>(y) * static_cast<std::size_t>(l.strideBytes);
        const uint8_t* row = src + rowOff;
        uint32_t* dst = out + static_cast<std::size_t>(y) * static_cast<std::size_t>(w);
        uint32_t held = pal[0];
        for (int g = 0; g < w / 16; ++g) {
            bool ok = true;
            if (valid) {
                const uint8_t* v = valid + rowOff + static_cast<std::size_t>(g) * groupBytes;
                for (int b = 0; b < groupBytes; ++b) ok = ok && v[b];
            }
            for (int px = 0; px < 16; ++px) {
                const int x = g * 16 + px;
                if (ok) {
                    const uint8_t index = uint8_t(bitmapPixelIndex(row, planes, x));
                    if (index || !sampleHold) held = pal[index];
                }
                dst[x] = ok ? held : voidColor;
            }
        }
    }
}

}  // namespace neost
