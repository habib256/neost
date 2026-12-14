#include "io/Nova.hpp"

#include <algorithm>
#include "core/StateArchive.hpp"

namespace {
constexpr uint8_t expand5(unsigned c) { return uint8_t((c << 3) | (c >> 2)); }
constexpr uint8_t expand6(unsigned c) { return uint8_t((c << 2) | (c >> 4)); }
constexpr uint32_t argb(unsigned r, unsigned g, unsigned b) {
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}
}

void Nova::setEnabled(bool enabled) {
    if (enabled == this->enabled()) return;
    if (enabled) vram_.resize(kVramSize);
    else vram_ = {};
    reset(false);
}

void Nova::reset(bool cold) {
    regs_ = {};
    if (cold) std::fill(vram_.begin(), vram_.end(), 0);
}

void Nova::serialize(StateArchive& ar, bool withLatches) {
    bool present = enabled();
    ar(present);
    ar.check(present == enabled(), "Nova configuration differs from the session");
    if (!present) return;
    auto& r = regs_;
    ar(r.crtc); ar(r.seq); ar(r.gdc); ar(r.attr); ar(r.palette);
    ar(r.crtcIndex); ar(r.seqIndex); ar(r.gdcIndex); ar(r.attrIndex);
    ar(r.misc); ar(r.subsystem); ar(r.feature); ar(r.key); ar(r.modeControl); ar(r.segment);
    ar(r.pelMask); ar(r.dacCommand); ar(r.dacMaskReads); ar(r.dacRead); ar(r.dacWrite);
    ar(r.attrData); ar(r.dacReading);
    if (withLatches) ar(r.latches);
    else if (ar.loading()) r.latches.fill(0);
    ar.check(r.crtcIndex < r.crtc.size() && r.seqIndex < r.seq.size() &&
             r.gdcIndex < r.gdc.size() && r.attrIndex < 0x40 &&
             r.dacRead < r.palette.size() && r.dacWrite < r.palette.size() &&
             r.dacMaskReads <= 4 && std::all_of(r.palette.begin(), r.palette.end(),
                                                [](uint8_t c) { return c <= 0x3F; }),
             "Nova register out of range");
    ar.raw(vram_.data(), vram_.size());
    if (ar.loading() && ar.ok() && !withLatches && planarAccess()) {
        // En v99, le chemin monochrome représentait le plan 0 sans entrelacement.
        // Reconstitue les quatre voies sans écraser un octet qui reste à convertir.
        for (unsigned i = kVramSize / 4; i-- > 0;) {
            const uint8_t value = vram_[i];
            vram_[4 * i] = value;
            std::fill_n(vram_.begin() + 4 * i + 1, 3, 0);
        }
    }
}

// [B] Tseng ET4000 Data Book (1990), § 4, port 3CD et CRTC 36.
// [F] Fenêtre de bank : A0..15 de l'ouverture Nova, couvert par une sonde
// synthétique ; le décodage des cycles hors plage reste à mesurer sur le GAL.
uint32_t Nova::memoryOffset(uint32_t offset, bool write) const {
    if (regs_.crtc[0x36] & 0x10) return offset;
    const unsigned bank = write ? regs_.segment & 15 : regs_.segment >> 4;
    return (bank << 16) | (offset & 0xFFFF);
}

bool Nova::packed() const {
    return (regs_.gdc[5] & 0x40) || (regs_.attr[0x10] & 0x40) || (regs_.dacCommand & 0x80);
}

bool Nova::planarAccess() const {
    return (regs_.gdc[6] & 1) && !(regs_.seq[4] & 8) && !packed();
}

// [B] Tseng ET4000 Data Book (1990), § 3.2.3 et § 4, GDC 0–8 :
// quatre verrous au cycle de lecture, comparaison des plans ou lecture d'un plan.
uint8_t Nova::readPlanes(const std::array<uint8_t, 4>& planes) const {
    if (!(regs_.gdc[5] & 8)) return planes[regs_.gdc[4] & 3];
    uint8_t result = 0xFF;
    for (unsigned plane = 0; plane < planes.size(); ++plane) {
        if (!(regs_.gdc[7] & (1u << plane))) continue;
        const uint8_t expected = (regs_.gdc[2] & (1u << plane)) ? 0xFF : 0;
        result &= uint8_t(~(planes[plane] ^ expected));
    }
    return result;
}

uint8_t Nova::readMemory(uint32_t offset) {
    const uint32_t address = memoryOffset(offset, false);
    if (!planarAccess()) return vram_[address];
    std::copy_n(vram_.begin() + ((address * 4) & (kVramSize - 1)), 4, regs_.latches.begin());
    return readPlanes(regs_.latches);
}

uint8_t Nova::peekMemory(uint32_t offset) const {
    const uint32_t address = memoryOffset(offset, false);
    if (!planarAccess()) return vram_[address];
    std::array<uint8_t, 4> planes;
    std::copy_n(vram_.begin() + ((address * 4) & (kVramSize - 1)), 4, planes.begin());
    return readPlanes(planes);
}

void Nova::writeMemory(uint32_t offset, uint8_t value) {
    const uint32_t address = memoryOffset(offset, true);
    if (!planarAccess()) {
        vram_[address] = value;
        return;
    }
    const auto& gdc = regs_.gdc;
    const unsigned mode = gdc[5] & 3;
    const unsigned rotate = gdc[3] & 7;
    const uint8_t rotated = uint8_t((value >> rotate) | (value << (8 - rotate)));
    const uint8_t mask = mode == 3 ? uint8_t(gdc[8] & rotated) : gdc[8];
    const uint32_t base = (address * 4) & (kVramSize - 1);
    for (unsigned plane = 0; plane < 4; ++plane) {
        const unsigned bit = 1u << plane;
        if (!(regs_.seq[2] & bit)) continue;
        const uint8_t latch = regs_.latches[plane];
        if (mode == 1) {
            vram_[base + plane] = latch;
            continue;
        }
        uint8_t data = rotated;
        if (mode == 2) data = (value & bit) ? 0xFF : 0;
        else if (mode == 3 || (gdc[1] & bit)) data = (gdc[0] & bit) ? 0xFF : 0;
        switch ((gdc[3] >> 3) & 3) {
        case 1: data &= latch; break;
        case 2: data |= latch; break;
        case 3: data ^= latch; break;
        }
        vram_[base + plane] = uint8_t((data & mask) | (latch & ~mask));
    }
}

// [B] Tseng ET4000 Data Book (1990), § 4 : ports VGA et registres indexés.
// [B] Sierra SC11487, « Command Register », p. 3-69 : quatre lectures du
// masque PEL. Un accès à la commande consomme la sélection de ce registre.
uint8_t Nova::readPort(uint32_t port, int64_t busClock) {
    auto& r = regs_;
    if (port == 0x3B4 || port == 0x3B5 || port == 0x3BA) {
        if (r.misc & 1) return 0xFF;
        port += 0x20;
    } else if ((port == 0x3D4 || port == 0x3D5 || port == 0x3DA) && !(r.misc & 1)) {
        return 0xFF;
    }
    switch (port) {
    case 0x3C0: return r.attrIndex;
    case 0x3C1: return r.attr[r.attrIndex & 0x1F];
    case 0x3C2: return 0x10;
    case 0x3C3: return r.subsystem;
    case 0x3C4: return r.seqIndex;
    case 0x3C5: return r.seq[r.seqIndex];
    case 0x3C6:
        if (r.dacMaskReads == 4) {
            r.dacMaskReads = 0;
            return r.dacCommand;
        }
        ++r.dacMaskReads;
        return r.pelMask;
    case 0x3C7: r.dacMaskReads = 0; return r.dacReading ? 3 : 0;
    case 0x3C8: r.dacMaskReads = 0; return uint8_t(r.dacWrite / 3);
    case 0x3C9: {
        r.dacMaskReads = 0;
        const uint8_t value = r.palette[r.dacRead];
        r.dacRead = (r.dacRead + 1) % r.palette.size();
        return value;
    }
    case 0x3CA: return r.feature;
    case 0x3CC: return r.misc;
    case 0x3CD: return r.segment;
    case 0x3CE: return r.gdcIndex;
    case 0x3CF: return r.gdc[r.gdcIndex];
    case 0x3D4: return r.crtcIndex;
    case 0x3D5:
        return r.crtcIndex < 0x30 || unlocked() ? r.crtc[r.crtcIndex] : 0;
    case 0x3D8: return r.modeControl;
    case 0x3DA: {
        r.attrData = false;
        // [F] Horloge indépendante à ~60 Hz pour l'attente de retrace du pilote.
        // Un relevé des quatre fronts VGA et du quartz par mode lèverait cette approximation.
        const uint64_t phase = uint64_t(std::max<int64_t>(0, busClock)) % (254 * 525);
        const bool retrace = phase / 254 >= 490 && phase / 254 < 492;
        const bool blank = phase / 254 >= 480 || phase % 254 >= 203;
        return uint8_t((retrace ? 8 : 0) | (blank ? 1 : 0));
    }
    default: return 0xFF;
    }
}

void Nova::writePort(uint32_t port, uint8_t value) {
    auto& r = regs_;
    if (port == 0x3B4 || port == 0x3B5 || port == 0x3B8 || port == 0x3BA) {
        if (r.misc & 1) return;
        port += 0x20;
    } else if ((port == 0x3D4 || port == 0x3D5 || port == 0x3D8 || port == 0x3DA) && !(r.misc & 1)) {
        return;
    }
    switch (port) {
    case 0x3BF: r.key = value; break;
    case 0x3C0:
        if (r.attrData) r.attr[r.attrIndex & 0x1F] = value;
        else r.attrIndex = value & 0x3F;
        r.attrData = !r.attrData;
        break;
    case 0x3C2: r.misc = value; break;
    case 0x3C3: r.subsystem = value; break;
    case 0x3C4: r.seqIndex = value & 7; break;
    case 0x3C5:
        if (r.seqIndex < 6 || unlocked()) r.seq[r.seqIndex] = value;
        break;
    case 0x3C6:
        if (r.dacMaskReads == 4) r.dacCommand = value & 0xE0;
        else r.pelMask = value;
        r.dacMaskReads = 0;
        break;
    case 0x3C7:
        r.dacMaskReads = 0;
        r.dacRead = uint16_t(value * 3);
        r.dacReading = true;
        break;
    case 0x3C8:
        r.dacMaskReads = 0;
        r.dacWrite = uint16_t(value * 3);
        r.dacReading = false;
        break;
    case 0x3C9:
        r.dacMaskReads = 0;
        r.palette[r.dacWrite] = value & 0x3F;
        r.dacWrite = (r.dacWrite + 1) % r.palette.size();
        break;
    case 0x3CD: r.segment = value; break;
    case 0x3CE: r.gdcIndex = value & 0xF; break;
    case 0x3CF: r.gdc[r.gdcIndex] = value; break;
    case 0x3D4: r.crtcIndex = value & 0x3F; break;
    case 0x3D5:
        if (r.crtcIndex >= 0x30 && !unlocked()) break;
        if ((r.crtc[0x11] & 0x80) && r.crtcIndex < 8) {
            if (r.crtcIndex == 7) r.crtc[7] = uint8_t((r.crtc[7] & ~0x10) | (value & 0x10));
            break;
        }
        r.crtc[r.crtcIndex] = value;
        break;
    case 0x3D8: r.modeControl = value; break;
    case 0x3DA: r.feature = value; break;
    }
}

uint8_t Nova::attributeColor(uint8_t index) const {
    const auto& r = regs_;
    uint8_t color = r.attr[index] & 0x3F;
    if (r.attr[0x10] & 0x80) color = uint8_t((color & 0x0F) | ((r.attr[0x14] & 3) << 4));
    return uint8_t(color | ((r.attr[0x14] & 0x0C) << 4));
}

bool Nova::render(std::vector<uint32_t>& pixels, int& width, int& height) const {
    const auto& r = regs_;
    const auto& crtc = r.crtc;
    if (!enabled() || !(r.subsystem & 1) || !(r.attrIndex & 0x20) ||
        (r.seq[0] & 3) != 3 || (r.seq[1] & 0x20) || !(r.attr[0x10] & 1) ||
        !(crtc[0x17] & 0x80)) return false;

    const bool hiColor = (r.dacCommand & 0x80) != 0;
    const bool rgb565 = (r.dacCommand & 0x40) != 0;
    const bool planar = !packed();
    if (planar && (!planarAccess() || (r.gdc[5] & 0x20))) return false;

    // [B] Tseng ET4000 Data Book (1990), § 4 : CRTC 01/07/12/33/35.
    // [D] DOSBox-X vga_draw.cpp:6615–6631 : pas de huit octets par unité CRTC en SVGA.
    const unsigned dots = (r.seq[1] & 1) ? 8 : 9;
    const unsigned programmedWidth = (unsigned(crtc[1]) + 1) * dots;
    // [B] Sierra SC11487, « HiCOLOR Modes », p. 3-68 : le DAC consomme deux
    // octets par pixel. D5 règle leur horloge (fronts opposés ou deux fronts
    // montants). [C, pilote] Joebar T4 compte 1 280 points CRTC pour 640 pixels,
    // aussi bien avec $A0 (RGB555) qu'avec $C0 (RGB565) dans la commande du DAC.
    const unsigned visibleWidth = hiColor ? programmedWidth / 2 : programmedWidth;
    const unsigned visibleHeight = 1 + (unsigned(crtc[0x12]) | ((crtc[7] & 2) << 7) |
                                       ((crtc[7] & 0x40) << 3) | ((crtc[0x35] & 4) << 8));
    const unsigned addressSize = !planar || (crtc[0x14] & 0x40) ? 4 : (crtc[0x17] & 0x40) ? 1 : 2;
    const unsigned stride = unsigned(crtc[0x13]) * 2 * addressSize * (planar ? 4 : 1);
    if (!stride || !visibleWidth || visibleWidth > 2048) return false;
    const unsigned start = (crtc[0x0D] | (crtc[0x0C] << 8) | ((crtc[0x33] & 3) << 16)) *
                           addressSize * (planar ? 4 : 1);

    std::array<uint32_t, 256> colors;
    for (unsigned i = 0; i < colors.size(); ++i) {
        const unsigned p = (i & r.pelMask) * 3;
        colors[i] = argb(expand6(r.palette[p]), expand6(r.palette[p + 1]), expand6(r.palette[p + 2]));
    }
    width = int(visibleWidth);
    height = int(visibleHeight);
    pixels.resize(visibleWidth * visibleHeight);
    for (unsigned y = 0; y < visibleHeight; ++y) {
        const unsigned line = start + y * stride;
        for (unsigned x = 0; x < visibleWidth; ++x) {
            uint32_t color;
            if (planar) {
                const unsigned group = (line + (x / 8) * 4) & (kVramSize - 1);
                uint8_t index = 0;
                for (unsigned plane = 0; plane < 4; ++plane)
                    index |= uint8_t(((vram_[group + plane] >> (7 - x % 8)) & 1) << plane);
                color = colors[attributeColor(index & r.attr[0x12])];
            } else if (hiColor) {
                const unsigned address = line + 2 * x;
                const unsigned word = vram_[address & (kVramSize - 1)] |
                                      (vram_[(address + 1) & (kVramSize - 1)] << 8);
                const unsigned red = expand5((word >> (rgb565 ? 11 : 10)) & 31);
                const unsigned green = rgb565 ? expand6((word >> 5) & 63) : expand5((word >> 5) & 31);
                color = argb(red, green, expand5(word & 31));
            } else {
                color = colors[vram_[(line + x) & (kVramSize - 1)]];
            }
            pixels[y * visibleWidth + x] = color;
        }
    }
    return true;
}
