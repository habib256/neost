// =============================================================================
//  BitmapView.cpp — cf. BitmapView.hpp.
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST.
// =============================================================================
#include "core/BitmapView.hpp"

#include "core/Shifter.hpp"
#include "core/Bus.hpp"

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

int bitmapPlanes(int planes) {
    return (planes == 1 || planes == 2 || planes == 8) ? planes : 4;
}

int bitmapWidthPx(const BitmapLayout& l) {
    const int groupBytes = 2 * bitmapPlanes(l.planes);
    if (l.strideBytes <= 0) return 0;
    return (l.strideBytes / groupBytes) * 16;
}

std::size_t bitmapBytes(const BitmapLayout& l) {
    if (l.strideBytes <= 0 || l.height <= 0) return 0;
    return static_cast<std::size_t>(l.strideBytes) * static_cast<std::size_t>(l.height);
}

void bitmapGrayPalette(int planes, uint32_t* out) {
    const int colors = 1 << bitmapPlanes(planes);
    for (int i = 0; i < colors; ++i)
        out[i] = 0xFF000000u | uint32_t(i * 255 / (colors - 1)) * 0x010101u;
}

void bitmapPalette(const uint16_t stPal[16], int planes, bool mono, bool gray,
                   uint32_t out[16]) {
    planes = planes == 8 ? 4 : bitmapPlanes(planes);
    if (gray) {
        bitmapGrayPalette(planes, out);
        for (int i = 1 << planes; i < 16; ++i) out[i] = 0xFFFFFFFFu;
        return;
    }
    if (mono && planes == 1) {
        // Moniteur monochrome : seule la polarité vient du registre 0, comme
        // Shifter::renderLine (« inv = (palette[0] & 0x777) ? 0 : 1 »).
        const bool inv = (stPal[0] & 0x777) == 0;
        const uint32_t white = 0xFFFFFFFFu, black = 0xFF000000u;
        for (int i = 0; i < 16; ++i) out[i] = ((i & 1) ^ (inv ? 1 : 0)) ? black : white;
        return;
    }
    // Couleur : les registres 0..2^plans-1, comme le Shifter les applique (moyenne
    // résolution = registres 0-3, haute sur moniteur couleur = registres 0-1).
    for (int i = 0; i < 16; ++i) out[i] = Shifter::stColorToArgb(stPal[i]);
}

uint8_t bitmapPixelIndex(const uint8_t* row, int planes, int x) {
    planes = bitmapPlanes(planes);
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
                    const uint8_t index = bitmapPixelIndex(row, planes, x);
                    if (index || !sampleHold) held = pal[index];
                }
                dst[x] = ok ? held : voidColor;
            }
        }
    }
}

}  // namespace neost
