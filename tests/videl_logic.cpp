// =============================================================================
//  videl_logic.cpp — VIDEL du Falcon030 nu (lot A) : modes de TOS 4.04, géométrie,
//  bordures, cadence, compteur vidéo, palettes, rendu d'une ligne.
//
//  Les valeurs de registres viennent des tables d'EmuTOS bios/videl.c @ 05285e5
//  (« tables that cover the same Falcon modes as TOS 4.04 », GPL v2 ou ultérieure,
//  (c) The EmuTOS development team), programmées dans l'ordre de set_videl_vga. [C].
//  Les attendus de largeur et de hauteur sont ceux d'EmuTOS (determine_width,
//  vgetsize). Ceux des fréquences sont les standards visés (VGA 31,47 kHz et 60 Hz,
//  télévision 15,6 kHz et 50 ou 60 Hz). La contrainte des bordures est interne : avec
//  les décalages de pipeline de Hatari, bordures et zone active doivent remplir la
//  fenêtre de blanking HBE…HBB, ce qui teste la conversion des unités en pixels.
// =============================================================================
#include "core/Bus.hpp"
#include "core/FalconRam.hpp"
#include "core/Framing.hpp"
#include "core/Shifter.hpp"
#include "core/StateArchive.hpp"
#include "core/Videl.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void check(const char* label, int64_t got, int64_t expected) {
    if (got == expected) return;
    ++g_failures;
    std::printf("  FAIL VIDEL %s : %lld attendu %lld\n", label, (long long)got, (long long)expected);
}

void checkRange(const char* label, double got, double lo, double hi) {
    if (got >= lo && got <= hi) return;
    ++g_failures;
    std::printf("  FAIL VIDEL %s : %.3f hors de [%.3f, %.3f]\n", label, got, lo, hi);
}

constexpr int64_t kBusPal = 8021247;   // 32,084988 MHz / 4 (quartz PAL du schéma rév. A)

// Bits de mode (EmuTOS include/biosdefs.h).
constexpr int VERTICAL = 0x100, COMPAT = 0x80, OVERSCAN = 0x40, PAL = 0x20, VGA = 0x10, COL80 = 0x08;

struct Entry { int mode, hht, hbb, hbe, hdb, hde, hss, vft, vbb, vbe, vdb, vde, vss; };

// Extrait des tables d'EmuTOS : toutes les profondeurs, 40 et 80 colonnes, compatibles,
// overscan, doublage et entrelacé.
const Entry kVga[] = {
    { 0x0010, 0x00c6, 0x008d, 0x0015, 0x022d, 0x0011, 0x0096, 0x0419, 0x03ff, 0x003f, 0x003f, 0x03ff, 0x0415 },
    { 0x0011, 0x0017, 0x0012, 0x0001, 0x020a, 0x0009, 0x0011, 0x0419, 0x03ff, 0x003f, 0x003f, 0x03ff, 0x0415 },
    { 0x0012, 0x00c6, 0x008d, 0x0015, 0x028a, 0x006b, 0x0096, 0x0419, 0x03ff, 0x003f, 0x003f, 0x03ff, 0x0415 },
    { 0x0013, 0x00c6, 0x008d, 0x0015, 0x029a, 0x007b, 0x0096, 0x0419, 0x03ff, 0x003f, 0x003f, 0x03ff, 0x0415 },
    { 0x0014, 0x00c6, 0x008d, 0x0015, 0x02ac, 0x0091, 0x0096, 0x0419, 0x03ff, 0x003f, 0x003f, 0x03ff, 0x0415 },
    { 0x0018, 0x00c6, 0x008d, 0x0015, 0x0273, 0x0050, 0x0096, 0x0419, 0x03ff, 0x003f, 0x003f, 0x03ff, 0x0415 },
    { 0x0019, 0x0017, 0x0012, 0x0001, 0x020e, 0x000d, 0x0011, 0x0419, 0x03ff, 0x003f, 0x003f, 0x03ff, 0x0415 },
    { 0x001a, 0x00c6, 0x008d, 0x0015, 0x02a3, 0x007c, 0x0096, 0x0419, 0x03ff, 0x003f, 0x003f, 0x03ff, 0x0415 },
    { 0x001b, 0x00c6, 0x008d, 0x0015, 0x02ab, 0x0084, 0x0096, 0x0419, 0x03ff, 0x003f, 0x003f, 0x03ff, 0x0415 },
    { 0x0092, 0x0017, 0x0012, 0x0001, 0x020e, 0x000d, 0x0011, 0x0419, 0x03af, 0x008f, 0x008f, 0x03af, 0x0415 },
    { 0x0098, 0x00c6, 0x008d, 0x0015, 0x0273, 0x0050, 0x0096, 0x0419, 0x03af, 0x008f, 0x008f, 0x03af, 0x0415 },
    { 0x0099, 0x0017, 0x0012, 0x0001, 0x020e, 0x000d, 0x0011, 0x0419, 0x03af, 0x008f, 0x008f, 0x03af, 0x0415 },
};
const Entry kPal[] = {
    { 0x0021, 0x003e, 0x0030, 0x0008, 0x0239, 0x0012, 0x0034, 0x0271, 0x0265, 0x002f, 0x007f, 0x020f, 0x026b },
    { 0x0022, 0x00fe, 0x00cb, 0x0027, 0x000c, 0x006d, 0x00d8, 0x0271, 0x0265, 0x002f, 0x007f, 0x020f, 0x026b },
    { 0x0023, 0x00fe, 0x00cb, 0x0027, 0x001c, 0x007d, 0x00d8, 0x0271, 0x0265, 0x002f, 0x007f, 0x020f, 0x026b },
    { 0x0024, 0x00fe, 0x00cb, 0x0027, 0x002e, 0x008f, 0x00d8, 0x0271, 0x0265, 0x002f, 0x007f, 0x020f, 0x026b },
    { 0x0028, 0x01fe, 0x0199, 0x0050, 0x03ef, 0x00a0, 0x01b2, 0x0271, 0x0265, 0x002f, 0x007f, 0x020f, 0x026b },
    { 0x002a, 0x01fe, 0x0199, 0x0050, 0x004d, 0x00fe, 0x01b2, 0x0271, 0x0265, 0x002f, 0x007f, 0x020f, 0x026b },
    { 0x002b, 0x01fe, 0x0199, 0x0050, 0x005d, 0x010e, 0x01b2, 0x0271, 0x0265, 0x002f, 0x007f, 0x020f, 0x026b },
    { 0x0062, 0x00fe, 0x00cb, 0x0027, 0x02ec, 0x008d, 0x00d8, 0x0271, 0x0265, 0x002f, 0x0057, 0x0237, 0x026b },
    { 0x0064, 0x00fe, 0x00cb, 0x0027, 0x000e, 0x00af, 0x00d8, 0x0271, 0x0265, 0x002f, 0x0057, 0x0237, 0x026b },
    { 0x006a, 0x01fe, 0x0199, 0x0050, 0x000d, 0x013e, 0x01b2, 0x0271, 0x0265, 0x002f, 0x0057, 0x0237, 0x026b },
    { 0x00a2, 0x003e, 0x0032, 0x0009, 0x023f, 0x001c, 0x0034, 0x0271, 0x0265, 0x002f, 0x006f, 0x01ff, 0x026b },
    { 0x00a9, 0x003e, 0x0032, 0x0009, 0x023f, 0x001c, 0x0034, 0x0271, 0x0265, 0x002f, 0x006f, 0x01ff, 0x026b },
    { 0x0122, 0x00fe, 0x00cb, 0x0027, 0x000c, 0x006d, 0x00d8, 0x0270, 0x0265, 0x002f, 0x007e, 0x020e, 0x026b },
    { 0x0128, 0x01fe, 0x0199, 0x0050, 0x03ef, 0x00a0, 0x01b2, 0x0270, 0x0265, 0x002f, 0x007e, 0x020e, 0x026b },
    { 0x012a, 0x01fe, 0x0199, 0x0050, 0x004d, 0x00fe, 0x01b2, 0x0270, 0x0265, 0x002f, 0x007e, 0x020e, 0x026b },
    { 0x016a, 0x01fe, 0x0199, 0x0050, 0x000d, 0x013e, 0x01b2, 0x0270, 0x0265, 0x002f, 0x0056, 0x0236, 0x026b },
};
const Entry kNtsc[] = {
    { 0x0001, 0x003e, 0x0030, 0x0008, 0x0239, 0x0012, 0x0034, 0x020d, 0x0201, 0x0016, 0x004d, 0x01dd, 0x0207 },
    { 0x0002, 0x00fe, 0x00c9, 0x0027, 0x000c, 0x006d, 0x00d8, 0x020d, 0x0201, 0x0016, 0x004d, 0x01dd, 0x0207 },
    { 0x0008, 0x01ff, 0x0197, 0x0050, 0x03f0, 0x009f, 0x01b4, 0x020d, 0x0201, 0x0016, 0x004d, 0x01dd, 0x0207 },
    { 0x000a, 0x01ff, 0x0197, 0x0050, 0x004d, 0x00fd, 0x01b4, 0x020d, 0x0201, 0x0016, 0x004d, 0x01dd, 0x0207 },
    { 0x0042, 0x00fe, 0x00c9, 0x0027, 0x02ec, 0x008d, 0x00d8, 0x020d, 0x0201, 0x0016, 0x0025, 0x0205, 0x0207 },
    { 0x0082, 0x003e, 0x0032, 0x0009, 0x023f, 0x001c, 0x0034, 0x020d, 0x0201, 0x0016, 0x004d, 0x01dd, 0x0207 },
    { 0x010a, 0x01ff, 0x0197, 0x0050, 0x004d, 0x00fd, 0x01b4, 0x020c, 0x0201, 0x0016, 0x004c, 0x01dc, 0x0207 },
};
const Entry kMono = { 0x0088, 0x001a, 0x0000, 0x0000, 0x020f, 0x000c, 0x0014, 0x03e9, 0x0000, 0x0000, 0x0043, 0x0363, 0x03e7 };

void w8(Videl& v, unsigned off, uint8_t x) { v.write8(0xFF8200u + off, x, 1); }
void w16(Videl& v, unsigned off, uint16_t x) {
    v.write8(0xFF8200u + off, uint8_t(x >> 8), 2);
    v.write8(0xFF8200u + off + 1, uint8_t(x), 2);
}
uint16_t r16(Videl& v, unsigned off) {
    return uint16_t((v.read8(0xFF8200u + off) << 8) | v.read8(0xFF8200u + off + 1));
}

// EmuTOS determine_width, determine_vctl, determine_regc0.
int widthWords(int mode) {
    int w = (mode & COL80) ? 40 : 20;
    w <<= (mode & 7);
    if ((mode & (OVERSCAN | VGA)) == OVERSCAN) w = w * 12 / 10;
    return w;
}
int vctl(int mode, Videl::Monitor mon) {
    int v;
    if (mode & VGA) { v = (mode & COL80) ? 0x08 : 0x04; if (mode & VERTICAL) v |= 1; }
    else { v = (mode & COL80) ? 0x04 : 0x00; if (mode & VERTICAL) v |= 2; }
    if (!(mode & COMPAT)) return v;
    switch (mode & 7) {
        case 0: if (!(mode & VGA) && mon == Videl::Monitor::Mono) v = 0x08; break;
        case 1: v = (mode & VGA) ? 0x09 : 0x04; break;
        case 2: v = (mode & VGA) ? 0x05 : 0x00; break;
        default: v = 0x04;
    }
    return v;
}
int regc0(int mode, Videl::Monitor mon) {
    if (mon == Videl::Monitor::Mono) return 0x80;
    if (mode & VGA) return 0x186;
    if ((mode & COMPAT) && (mode & 7) != 0) return mon == Videl::Monitor::Tv ? 0x83 : 0x81;
    return mon == Videl::Monitor::Tv ? 0x183 : 0x181;
}

// set_videl_vga d'EmuTOS, sans la synchronisation sur la VBL.
void program(Videl& v, const Entry& p, Videl::Monitor mon) {
    v.setMonitor(mon);
    const int mode = p.mode;
    w8(v, 0x0A, (mode & PAL) ? 2 : 0);
    w16(v, 0x82, uint16_t(p.hht)); w16(v, 0x84, uint16_t(p.hbb)); w16(v, 0x86, uint16_t(p.hbe));
    w16(v, 0x88, uint16_t(p.hdb)); w16(v, 0x8A, uint16_t(p.hde)); w16(v, 0x8C, uint16_t(p.hss));
    w16(v, 0xA2, uint16_t(p.vft)); w16(v, 0xA4, uint16_t(p.vbb)); w16(v, 0xA6, uint16_t(p.vbe));
    w16(v, 0xA8, uint16_t(p.vdb)); w16(v, 0xAA, uint16_t(p.vde)); w16(v, 0xAC, uint16_t(p.vss));
    w8(v, 0x60, 0);
    w16(v, 0x0E, 0);
    const int lw = widthWords(mode), vc = vctl(mode, mon);
    w16(v, 0x10, uint16_t(lw)); w16(v, 0xC2, uint16_t(vc)); w16(v, 0xC0, uint16_t(regc0(mode, mon)));
    w16(v, 0x66, 0);
    switch (mode & 7) {
        case 0: if (mon == Videl::Monitor::Mono) w8(v, 0x60, 2); else w16(v, 0x66, 0x400); break;
        case 1: w8(v, 0x60, 1); w16(v, 0x10, uint16_t(lw)); w16(v, 0xC2, uint16_t(vc)); break;
        case 2: if (mode & COMPAT) w8(v, 0x60, 0); break;
        case 3: w16(v, 0x66, 0x10); break;
        default: w16(v, 0x66, 0x100); break;
    }
}

void checkMode(const Entry& p, Videl::Monitor mon) {
    Videl v;
    program(v, p, mon);
    char label[96];
    const int mode = p.mode;
    const int bpps[] = {1, 2, 4, 8, 16};
    const int bpp = bpps[mode & 7];
    const auto L = v.layout();
    std::snprintf(label, sizeof label, "mode $%04x bpp", mode);
    check(label, L.bpp, bpp);
    std::snprintf(label, sizeof label, "mode $%04x largeur", mode);
    check(label, L.xsize, widthWords(mode) * 16 / bpp);
    const int vc = vctl(mode, mon);
    int h = p.vde - p.vdb;
    if (!(vc & 2)) h >>= 1;
    if (vc & 1) h >>= 1;
    std::snprintf(label, sizeof label, "mode $%04x hauteur", mode);
    check(label, L.ysize, h);
    if (mon != Videl::Monitor::Mono) {
        // Fenêtre visible HBE…HBB, en pixels de la zone active.
        const int ppu = std::max(1, v.divider() / v.cyclesPerPixel());
        const int window = ((p.hht & 0x1FF) + 2 + (p.hbb & 0x1FF) - (p.hbe & 0x1FF)) * ppu;
        // (Retiré le 2026-12-04 : « bordures + zone = fenêtre » recopiait la formule de
        // layout(), qui pose la bordure droite comme le reste de la fenêtre, et ne pouvait pas
        // échouer. Les bordures chiffrées à la main sont dans testGeometry.)
        // Bordure gauche (décalage de pipeline de Hatari) : jamais plus d'une unité au-delà
        // de la fenêtre.
        std::snprintf(label, sizeof label, "mode $%04x zone active dans la fenêtre", mode);
        check(label, L.left + L.xsize <= window + 3 * ppu, 1);
        // [B] VTG Cook Book rév. A2 (Atari, E. Dariel, 12-12-91), § 6 : HDE = d − fd − d3, la
        // fin du DE tombe d3 unités après HDE dans la seconde demi-ligne ; d3 = 128 / bpp
        // pixels (le pipeline de 8 mots), 0 en true color. [C] Les tables de TOS 4.04 placent
        // ainsi la fin du DE exactement LWD pixels après son début, quand celui-ci suit
        // HDB et le retard du tableau 1 du Cook Book (cf. Videl::layout). Juge du retard
        // HDB → DE, hors bordure gauche rognée à 0 (VGA sans bordure).
        if (L.left > 0) {
            const int cyc = v.cyclesPerPixel(), div = v.divider();
            const int d3 = bpp == 16 ? 0 : (128 / bpp + 2) * cyc / div;
            const int deEnd = (p.hht & 0x1FF) + 2 + (p.hde & 0x1FF) + d3;
            const int deStart = L.left / ppu + (p.hbe & 0x1FF);
            // [F] Seul écart : $0010 (VGA 320 × 480, deux couleurs), 3 pixels de trop. La
            // table de TOS 4.04 de ce mode ne suit pas le Cook Book, ou le pipeline du mode
            // duochrome en VGA diffère (le Cook Book n'a pas de ligne pour lui) ; $0028 (RGB,
            // deux couleurs) tombe juste. Tranché par une capture sur un Falcon.
            std::snprintf(label, sizeof label, "mode $%04x fin de l'image = HDE + d3", mode);
            check(label, (deEnd - deStart) * ppu, L.xsize + (mode == 0x0010 ? 3 : 0));
        }
    }
    const auto t = v.timing(kBusPal, 0);
    std::snprintf(label, sizeof label, "mode $%04x cadence valide", mode);
    check(label, t.valid, 1);
    std::snprintf(label, sizeof label, "mode $%04x fréquence ligne (kHz)", mode);
    if (mon == Videl::Monitor::Vga) checkRange(label, t.lineHz / 1000, 31.3, 31.6);
    else if (mon == Videl::Monitor::Mono) checkRange(label, t.lineHz / 1000, 35.6, 35.9);
    else checkRange(label, t.lineHz / 1000, 15.5, 15.8);
    std::snprintf(label, sizeof label, "mode $%04x fréquence trame (Hz)", mode);
    if (mon == Videl::Monitor::Vga) checkRange(label, t.fieldHz, 59.8, 60.1);
    else if (mon == Videl::Monitor::Mono) checkRange(label, t.fieldHz, 71.0, 71.5);
    else if (mode & PAL) checkRange(label, t.fieldHz, 49.9, 50.2);
    else checkRange(label, t.fieldHz, 59.4, 60.0);
    // Une ligne NeoST de la trame suivante a la même durée ; les deux trames d'une paire
    // couvrent ensemble toutes les demi-lignes.
    const auto t1 = v.timing(kBusPal, 1);
    // [A] Falcon030 de redpixel (Atari-Forum p486989, p487001, p487008) : la broche DE dure 320 ou 640
    // pixels exactement dans quatre modes RGB. Les tables de TOS donnent la même largeur partout ailleurs.
    std::snprintf(label, sizeof label, "mode $%04x DE = largeur affichée", mode);
    // Deux couleurs et True Color en VGA : 4 unités de plus dans la table de TOS 4.04 ([C]), 3 en $0010.
    const int more = (mode & VGA) && (bpp == 1 || bpp == 16) ? (mode == 0x0010 ? 3 : 4) : 0;
    const double wide = (double(L.xsize) * v.cyclesPerPixel() + more * v.divider()) * kBusPal / double(v.baseHz(kBusPal));
    checkRange(label, t.lineEndCycle - t.lineStartCycle, wide - 1.01, wide + 1.01);
    std::snprintf(label, sizeof label, "mode $%04x lignes sur deux trames", mode);
    check(label, (t.linesPerFrame + t1.linesPerFrame) * 2 * t.dbl, ((p.vft & 0x7FF) + 1) * 2);
    std::snprintf(label, sizeof label, "mode $%04x DE dans la ligne", mode);
    check(label, t.lineStartCycle >= 0 && t.lineStartCycle < t.lineEndCycle &&
                 t.lineEndCycle < t.cyclesPerLine, 1);
    std::snprintf(label, sizeof label, "mode $%04x lignes affichées", mode);
    check(label, t.displayLines * (t.interlace ? 2 : 1), h);
}

void testModes() {
    for (const auto& p : kVga) checkMode(p, Videl::Monitor::Vga);
    for (const auto& p : kPal) { checkMode(p, Videl::Monitor::Rgb); checkMode(p, Videl::Monitor::Tv); }
    for (const auto& p : kNtsc) checkMode(p, Videl::Monitor::Rgb);
    checkMode(kMono, Videl::Monitor::Mono);
}

// Géométries chiffrées, à la main.
void testGeometry() {
    {   // VGA 640 × 480 × 16 (mode $001A) : aucune bordure, 800 horloges à 25,175 MHz.
        Videl v; program(v, kVga[7], Videl::Monitor::Vga);
        const auto L = v.layout(); const auto t = v.timing(kBusPal, 0);
        check("VGA 640x480 bordure gauche", L.left, 0);
        check("VGA 640x480 bordure droite", L.right, 0);
        check("VGA 640x480 hauteur", L.height, 480);
        check("VGA 640x480 cycles par ligne", t.cyclesPerLine, 255);
        check("VGA 640x480 lignes par trame", t.linesPerFrame, 525);
        check("VGA 640x480 première ligne affichée", t.dispStartLine, 31);
        check("VGA 640x480 lignes affichées", t.displayLines, 480);
    }
    {   // VGA, ST basse compatible (mode $0092, bureau de TOS 4.04).
        Videl v; program(v, kVga[9], Videl::Monitor::Vga);
        const auto L = v.layout(); const auto t0 = v.timing(kBusPal, 0), t1 = v.timing(kBusPal, 1);
        check("VGA ST basse : palette ST", v.stCompatible(), 1);
        check("VGA ST basse bordure gauche", L.left, 8);
        check("VGA ST basse bordure droite", L.right, 8);
        check("VGA ST basse image", L.width * 1000 + L.height, 336 * 1000 + 200);
        check("VGA ST basse cycles par ligne doublée", t0.cyclesPerLine, 510);
        check("VGA ST basse lignes, trame paire", t0.linesPerFrame, 262);
        check("VGA ST basse lignes, trame impaire", t1.linesPerFrame, 263);
        check("VGA ST basse lignes affichées", t0.displayLines, 200);
    }
    {   // RGB PAL 320 × 200 × 16 Falcon (mode $0022) : la trame 50 Hz du ST.
        Videl v; program(v, kPal[1], Videl::Monitor::Rgb);
        const auto L = v.layout(); const auto t = v.timing(kBusPal, 0);
        // 34 pixels entre DE et l'image (cf. Videl::layout) : 40, et non 38 avec les 32 du Cook Book.
        check("RGB 320x200 bordures", L.left * 1000 + L.right, 40 * 1000 + 60);
        check("RGB 320x200 bordures haut/bas", L.top * 1000 + L.bottom, 40 * 1000 + 43);
        check("RGB 320x200 cycles par ligne", t.cyclesPerLine, 512);
        check("RGB 320x200 lignes par trame", t.linesPerFrame, 313);
        check("RGB 320x200 première ligne affichée", t.dispStartLine, 63);
    }
    {   // Moniteur mono (mode $0088) : la trame 71 Hz du ST, sans bordure.
        Videl v; program(v, kMono, Videl::Monitor::Mono);
        const auto L = v.layout(); const auto t = v.timing(kBusPal, 0);
        check("mono 640x400", L.width * 1000 + L.height, 640 * 1000 + 400);
        check("mono cycles par ligne", t.cyclesPerLine, 224);
        check("mono lignes par trame", t.linesPerFrame, 501);
    }
    {   // RGB PAL entrelacé 640 × 400 (mode $012A) : 625 demi-lignes, 312 puis 313 lignes.
        Videl v; program(v, kPal[14], Videl::Monitor::Rgb);
        const auto L = v.layout();
        check("entrelacé hauteur", L.ysize, 400);
        check("entrelacé lignes, champ pair", v.timing(kBusPal, 0).linesPerFrame, 312);
        check("entrelacé lignes, champ impair", v.timing(kBusPal, 1).linesPerFrame, 313);
        check("entrelacé lignes affichées par champ", v.timing(kBusPal, 0).displayLines, 200);
    }
    {   // « 1600 x 600 » (Archangel) : registres relevés sous NeoST, timings RGB compatibles
        // ST, LWD = $190 (1 600 pixels en 4 plans), VMD = $A. La limite de présentation de
        // 1 024 pixels en coupait la droite ; le dernier pixel de la ligne doit être rendu.
        Videl v; v.setMonitor(Videl::Monitor::Rgb);
        w8(v, 0x60, 0);
        w16(v, 0x82, 0x03E); w16(v, 0x84, 0x032); w16(v, 0x86, 0x009); w16(v, 0x88, 0x23D);
        w16(v, 0x8A, 0x02E); w16(v, 0x8C, 0x034); w16(v, 0xA2, 0x270); w16(v, 0xA4, 0x26C);
        w16(v, 0xA6, 0x00F); w16(v, 0xA8, 0x00F); w16(v, 0xAA, 0x26A); w16(v, 0xAC, 0x26A);
        w16(v, 0xC0, 0x081); w16(v, 0x10, 0x190); w16(v, 0xC2, 0x00A);
        const auto L = v.layout();
        check("1600x600 largeur", L.xsize, 1600);
        check("1600x600 hauteur", L.ysize, 603);
        std::vector<uint8_t> ram(0x1000, 0);
        // Entrelacé : le champ rendu lit la ligne 0 ou la 1 (800 octets plus loin) et
        // peint la rangée 0 ou 1 ; le pixel 1599 est posé sur les deux lignes.
        ram[793] = 0x01; ram[800 + 793] = 0x01;        // groupe 99, plan 0, bit 0 → pixel 1599
        w16(v, 0x42, 0x0F00);                          // couleur ST 1 : rouge
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        const auto& F = v.frameLayout();
        const size_t w = size_t(v.pictureWidth());
        const uint32_t p0 = v.picture()[size_t(F.top) * w + F.left + 1599];
        const uint32_t p1 = v.picture()[size_t(F.top + 1) * w + F.left + 1599];
        check("1600x600 pixel 1599 rendu", p0 == 0xFFFF0000u || p1 == 0xFFFF0000u, 1);
        // Image plus grande que kMaxStatePicture : hors de l'état. Reprise à la même taille,
        // l'écran reste ; ailleurs, une image noire de la bonne taille.
        std::vector<uint8_t> blob;
        { auto sv = StateArchive::saver(blob); v.serialize(sv); }
        check("1600x600 : image hors de l'état", blob.size() < 200000, 1);
        const auto before = v.picture();
        { auto ld = StateArchive::loader(blob.data(), blob.size()); v.serialize(ld);
          check("1600x600 : état relu", ld.ok() && ld.consumed(), 1); }
        check("1600x600 : l'écran reste à la reprise", v.picture() == before, 1);
        Videl other;
        { auto ld = StateArchive::loader(blob.data(), blob.size()); other.serialize(ld);
          check("1600x600 : état relu par un autre VIDEL", ld.ok() && ld.consumed(), 1); }
        check("1600x600 : image noire de même taille", other.picture().size() == before.size()
              && other.picture()[size_t(F.top) * w + F.left + 1599] == 0xFF000000u, 1);
    }
}

// Registres : masques, $FF8260, palettes.
void testRegisters() {
    Videl v;
    v.setMonitor(Videl::Monitor::Vga);
    v.write8(0xFF9804, 0xFF, 4); v.write8(0xFF9805, 0xAA, 4); v.write8(0xFF9806, 0xBB, 4); v.write8(0xFF9807, 0xFF, 4);
    check("palette Falcon R G 0 B", (uint32_t(v.read8(0xFF9804)) << 24) | (uint32_t(v.read8(0xFF9805)) << 16) |
                                    (uint32_t(v.read8(0xFF9806)) << 8) | v.read8(0xFF9807), 0xFCA800FC);
    w8(v, 0x40, 0x07);
    check("palette ST, octet répliqué", r16(v, 0x40), 0x0707);
    w16(v, 0x42, 0xFFFF);
    check("palette ST sur 12 bits", r16(v, 0x42), 0x0FFF);
    w8(v, 0x0A, 0xFE);
    check("$FF820A bits 2-7 à 0", v.read8(0xFF820A), 0x02);
    w16(v, 0x0E, 0xFFFF);
    check("$FF820E sur 9 bits", r16(v, 0x0E), 0x01FF);
    w8(v, 0x60, 1);
    check("$FF8260 = 1 en VGA : LWD", r16(v, 0x10), 0x50);
    check("$FF8260 = 1 en VGA : VMD", r16(v, 0xC2), 0x09);
    check("$FF8260 = 1 : 2 plans", v.bpp(), 2);
    v.setMonitor(Videl::Monitor::Rgb);
    v.setMonitor(Videl::Monitor::Mono);
    w8(v, 0x60, 2);
    check("$FF8260 = 2 en mono : VMD (VIDEL.A05 § 2, DIAGS/VIDEO.S)", r16(v, 0xC2), 0x08);
    v.setMonitor(Videl::Monitor::Rgb);
    w8(v, 0x60, 2);
    check("$FF8260 = 2 en RGB : LWD", r16(v, 0x10), 0x28);
    check("$FF8260 = 2 en RGB : VMD entrelacé", r16(v, 0xC2), 0x06);
    w16(v, 0x66, 0x0010);
    check("SPSHIFT 256 couleurs", v.bpp(), 8);
    check("SPSHIFT rend la palette Falcon", v.stCompatible(), 0);
    w16(v, 0x66, 0x0500);
    check("SPSHIFT 2 couleurs prioritaire", v.bpp(), 1);
    w16(v, 0x66, 0x0010);
    w8(v, 0x01, 0x12); w8(v, 0x03, 0x34); w8(v, 0x0D, 0x56);
    check("base basse : le bit 1 reste au cumul des lignes", v.base(), 0x123456);
    w8(v, 0x03, 0x35);
    check("écrire l'octet moyen efface l'octet bas", v.read8(0xFF820D), 0);
}

// Compteur vidéo au faisceau, écriture, rendu à l'adresse écrite.
void testCounter() {
    Videl v;
    program(v, kPal[1], Videl::Monitor::Rgb);    // RGB 320 × 200 × 16 : 160 octets par ligne
    w8(v, 0x01, 0x01); w8(v, 0x03, 0x00);        // base $010000
    int64_t beam = 0;
    v.setBeamClock([&] { return beam; });
    v.beginFrame(kBusPal);
    const auto& t = v.frameTiming();
    check("bus libre pendant la bordure verticale", v.ramWait16(0), 0);
    beam = int64_t(t.dispStartLine + 3) * t.cyclesPerLine;
    check("bus libre avant la lecture vidéo", v.ramWait16(0), 0);
    beam += t.lineStartCycle;
    // 16 couleurs : 40 longs par ligne, donc trois rafales. La troisième part à 17 longs affichés, plus
    // quatre horloges de 16 MHz jusqu'au RAS (docs/BUS_FALCON_MESURES.md, § « Dates de VREQ par rapport à RAS0 et à DE »).
    const int64_t third = 2 * int64_t(t.lineEndCycle - t.lineStartCycle) * 17 / 40 + 4;
    beam += (third + 2) / 2;
    check("rafale vidéo en cours", v.ramWait16(0) > 0, 1);
    check("attente décrémentée à 16 MHz", v.ramWait16(1), v.ramWait16(0) - 1);
    beam += t.lineEndCycle - t.lineStartCycle - (third + 2) / 2;
    check("bus libre en fin de lecture vidéo", v.ramWait16(0), 0);
    beam = 0;
    check("compteur avant l'affichage", v.counter(), 0x010000);
    beam = int64_t(t.dispStartLine + 3) * t.cyclesPerLine + t.lineStartCycle - 1;
    check("compteur au début de la ligne 3", v.counter(), 0x010000 + 3 * 160);
    beam = int64_t(t.dispStartLine + 3) * t.cyclesPerLine + t.lineEndCycle;
    check("compteur après le DE de la ligne 3", v.counter(), 0x010000 + 4 * 160);
    beam = int64_t(t.dispStartLine + 3) * t.cyclesPerLine + (t.lineStartCycle + t.lineEndCycle) / 2;
    const uint32_t mid = v.counter();
    check("compteur au milieu du DE", mid > 0x010000 + 3 * 160 && mid < 0x010000 + 4 * 160 && !(mid & 3), 1);
    beam = int64_t(t.dispStartLine + t.displayLines + 5) * t.cyclesPerLine;
    check("compteur après la dernière ligne", v.counter(), 0x010000 + 200 * 160);
    // Avant la première rafale : le compteur écrit se perd, la base écrite est prise (netlist du COMBEL).
    beam = 0;
    w8(v, 0x09, 0x40);
    check("compteur écrit avant la première rafale : perdu", v.counter(), 0x010000);
    std::vector<uint8_t> ram(0x20000, 0);
    ram[0x012044] = 0x80;                         // pixel 0 de la ligne 0 = couleur 1
    v.write8(0xFF9804, 0xFC, 4); v.write8(0xFF9805, 0x00, 4); v.write8(0xFF9807, 0x00, 4);
    w8(v, 0x03, 0x20);
    w8(v, 0x0D, 0x46);
    check("base écrite avant la première rafale : prise", v.counter(), 0x012046);
    v.renderLine(0, ram.data(), ram.size());
    const auto& L = v.frameLayout();
    check("ligne lue sur un mot long", v.picture()[size_t(L.top) * v.pictureWidth() + L.left], 0xFFFF0000u);
    beam = int64_t(t.dispStartLine + 2) * t.cyclesPerLine;
    w8(v, 0x03, 0x00);
    check("base écrite pendant l'image : trame suivante", v.counter() >> 8, 0x0121);
    w8(v, 0x07, 0x30);
    check("compteur écrit pendant l'image", (v.counter() >> 8) & 0xFF, 0x30);
    w8(v, 0x09, 0x43);
    check("compteur : bits 1-0 à zéro", v.counter() & 0xFF, 0x40);
    // Nouvelle trame : retour à la base.
    beam = 0;
    v.beginFrame(kBusPal);
    check("compteur rechargé au début de trame", v.counter(), 0x010000);

    // En VGA doublé, les deux balayages d'une ligne source demandent de la RAM.
    Entry doubled = kVga[4];                       // 320 pixels True Color
    doubled.mode |= VERTICAL;
    program(v, doubled, Videl::Monitor::Vga);
    v.beginFrame(kBusPal);
    const auto& dt = v.frameTiming();
    int occupied[2] = {};
    const int64_t first = int64_t(dt.dispStartLine + 1) * dt.cyclesPerLine;
    for (int tick = 0; tick < 2 * dt.cyclesPerLine; ++tick) {
        beam = first + tick / 2;
        occupied[tick / dt.cyclesPerLine] += v.ramWait16(tick & 1) > 0;
    }
    check("rafales du premier balayage VGA doublé", occupied[0] > 0, 1);
    check("rafales du second balayage VGA doublé", occupied[1], occupied[0]);
}

// Partage de la ST-RAM : dates des rafales et débit du blitter contre les captures de redpixel.
// [A] Falcon030, Atari-Forum p486989, p487001, p487008 et p484654, relues le 2026-12-28.
void testRamSharing() {
    using namespace falcon_ram;
    check("rafraîchissement : accès commencé avec le RAS", stall(0, kRefreshClocks, 4), 4);
    check("rafraîchissement : accès commencé deux horloges avant", stall(-2, kRefreshClocks, 4), 6);
    check("rafraîchissement : accès commencé trois horloges après", stall(3, kRefreshClocks, 4), 1);
    check("rafraîchissement : libre quatre horloges après", stall(4, kRefreshClocks, 4), 0);

    // Processeur à 8 MHz : [A] table relevée sur les captures ID 8 et 11 (date de l'AS↓ comptée depuis le RAS↓, attente en
    // horloges de 16 MHz), docs/BUS_FALCON_MESURES.md § « Loi du retard à 8 MHz ».
    const struct { int x, d, wait; } slow[] = {
        {-3, 4, 6}, {-2, 4, 6}, {-1, 4, 4}, {0, 4, 4}, {1, 4, 2}, {2, 4, 2}, {3, 4, 0}, {-8, 4, 0},
        {-1, 10, 10}, {1, 10, 8}, {3, 10, 6}, {9, 10, 0},
        {-3, 20, 22}, {-2, 20, 22}, {-1, 20, 20}, {0, 20, 20}, {1, 20, 18}, {7, 20, 12}, {8, 20, 12}, {17, 20, 2}, {18, 20, 2}, {19, 20, 0},
    };
    for (const auto& s : slow)
        check(("8 MHz, durée " + std::to_string(s.d) + ", accès à " + std::to_string(s.x)).c_str(), stall(s.x, s.d, 8), s.wait);

    // Dates des VREQ servies, en µs depuis le front montant de DE (médianes de 600 lignes).
    struct Rgb { const char* name; Entry e; std::vector<double> us; };
    const Rgb modes[] = {
        {"320 x 200 x 256", kPal[2], {-4.23, -2.49, 8.42, 16.90, 25.38}},
        {"320 x 200 True Color", kPal[3], {-4.23, -2.49, 4.24, 8.48, 12.72, 16.96, 21.20, 25.44, 29.68, 33.92}},
        {"640 x 200 x 256", kPal[6], {-3.11, -1.43, 4.22, 8.46, 12.70, 16.94, 21.17, 25.41, 29.65, 33.89}},
    };
    for (const Rgb& m : modes) {
        Videl v;
        program(v, m.e, Videl::Monitor::Rgb);
        int64_t beam = 0;
        v.setBeamClock([&] { return beam; });
        v.beginFrame(kBusPal);
        const auto& t = v.frameTiming();
        const int64_t line = int64_t(t.dispStartLine + 20) * t.cyclesPerLine;
        std::vector<double> got;
        int last = 0;
        for (int tick = 0; tick < 2 * t.cyclesPerLine; ++tick) {
            beam = line + tick / 2;
            const int w = v.ramWait16(tick & 1, 0, 1);       // accès d'une horloge : aucun effet d'avance
            if (w > last) got.push_back((tick - 2 * t.lineStartCycle - 4) * 1e6 / (2.0 * kBusPal));
            last = w;
        }
        check((std::string(m.name) + " : nombre de rafales").c_str(), int64_t(got.size()), int64_t(m.us.size()));
        for (std::size_t i = 0; i < got.size() && i < m.us.size(); ++i)
            checkRange((std::string(m.name) + " : date de la rafale " + std::to_string(i + 1)).c_str(),
                       got[i], m.us[i] - 0.13, m.us[i] + 0.13);
    }

    // [A] redpixel p486145, MONO. Les deux demandes précèdent même le début de la ligne du modèle.
    // Retirer les quatre horloges de service supposées [F] pour comparer VREQ à DE.
    {
        Videl mono;
        program(mono, kMono, Videl::Monitor::Mono);
        int64_t now = 0;
        mono.setBeamClock([&] { return now; });
        mono.beginFrame(kBusPal);
        const auto& timing = mono.frameTiming();
        const int64_t de = 2 * (int64_t(timing.dispStartLine + 20) * timing.cyclesPerLine + timing.lineStartCycle);
        std::vector<double> advance;
        int prev = 0;
        for (int tick = -140; tick < 0; ++tick) {
            now = (de + tick) / 2;
            const int wait = mono.ramWait16((de + tick) & 1, 0, 1);
            if (wait > prev) advance.push_back((4 - tick) * 1e6 / (2.0 * kBusPal));
            prev = wait;
        }
        check("mono : deux rafales avant DE", int64_t(advance.size()), 2);
        if (advance.size() == 2) {
            checkRange("mono : avance de VREQ 1 en µs", advance[0], 6.44, 6.57);
            checkRange("mono : avance de VREQ 2 en µs", advance[1], 4.76, 4.90);
        }
    }

    // Blitter en HOG pendant l'affichage 640 x 480 x 256 en VGA : 8 619 164 CPUCLK pour 1 048 576 accès.
    Videl v;
    program(v, kVga[8], Videl::Monitor::Vga);
    int64_t beam = 0;
    v.setBeamClock([&] { return beam; });
    v.beginFrame(kBusPal);
    const auto& t = v.frameTiming();
    const int64_t frame = 2 * int64_t(t.cyclesPerLine) * t.linesPerFrame;
    int64_t accesses = 0, clk = 0;
    while (clk < frame) {
        beam = clk / 2;
        clk += 5 + wait(clk, 5, [&](int ahead) { return v.ramOccupation(int(clk & 1), ahead, 5); });
        ++accesses;
    }
    checkRange("blitter en HOG, horloges par accès", double(clk) / double(accesses), 8.220 * 0.99, 8.220 * 1.01);
}

uint32_t falconArgb(int r, int g, int b);

// Rendu d'une ligne : plans, défilement fin, 2 couleurs, 16 bits, overlay, mono.
void testRender() {
    std::vector<uint8_t> ram(0x10000, 0);
    {   // 4 plans Falcon, VGA 640 × 480 (mode $001A), couleur 5 au pixel 3.
        Videl v; program(v, kVga[7], Videl::Monitor::Vga);
        for (unsigned i = 0; i < 16; ++i) { v.write8(0xFF9800 + 4 * i, uint8_t(i * 16), 4); }
        ram[0] = 0x10; ram[4] = 0x10;              // plans 0 et 2, bit 12 → pixel 3
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        const auto& L = v.frameLayout();
        const uint32_t* row = v.picture().data() + size_t(L.top) * v.pictureWidth() + L.left;
        check("4 plans : pixel 3 = couleur 5", row[3], 0xFF000000u | (uint32_t(0x50 | (0x50 >> 6)) << 16));
        check("4 plans : pixel 2 = couleur 0", row[2], 0xFF000000u);
        // Défilement fin de 2 pixels avec lecture anticipée : le pixel 3 passe en 1, le pas
        // de ligne gagne un groupe de 4 mots.
        w8(v, 0x65, 2);
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        check("défilement fin : pixel 1", row[1], 0xFF000000u | (uint32_t(0x50 | (0x50 >> 6)) << 16));
        ram[328] = 0x20;                           // ligne 1 à 2 × (160 + 4) octets, pixel 2
        v.renderLine(1, ram.data(), ram.size());
        const uint32_t* row1 = row + v.pictureWidth();
        check("défilement fin : pas de ligne + 1 groupe", row1[0], 0xFF100000u);
        ram[328] = 0;
    }
    {   // 16 bits, puis overlay : le bit 5 ne compte plus dans le vert.
        Videl v; program(v, kVga[4], Videl::Monitor::Vga);    // $0014 : 320 × 480 16 bits
        ram[0] = 0x00; ram[1] = 0x20;              // seul le bit 5
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        const auto& L = v.frameLayout();
        const uint32_t* row = v.picture().data() + size_t(L.top) * v.pictureWidth() + L.left;
        check("16 bits : bit 5 = vert faible", row[0], 0xFF000400u);
        w16(v, 0x66, 0x0300);
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        check("overlay : bit 5 hors du vert", row[0], 0xFF000000u);
        ram[0] = ram[1] = 0;
    }
    {   // Mono : polarité par la couleur ST 0.
        Videl v; program(v, kMono, Videl::Monitor::Mono);
        w16(v, 0x40, 0x0FFF);
        ram[0] = 0x80;
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        check("mono : encre noire sur blanc", v.picture()[0], 0xFF000000u);
        check("mono : fond blanc", v.picture()[1], 0xFFFFFFFFu);
        // [B] Spécification A5 § 4.5 : seul le bit 0 du registre 0 choisit la polarité.
        w16(v, 0x40, 0x0770);
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        check("mono : bit 0 du registre 0 à 0 = vidéo inverse", v.picture()[1], 0xFF000000u);
        ram[0] = 0;
    }
    {   // Deux couleurs Falcon (SPSHIFT bit 10) : la banque s'applique sous 8 plans ([B] A5).
        Videl v; program(v, kVga[0], Videl::Monitor::Vga);   // $0010 : 320 × 480, 2 couleurs
        v.write8(0xFF9800 + 4 * 17, 0xFC, 4);
        ram[0] = 0x80;                                       // pixel 0 = couleur 1
        w16(v, 0x66, 0x0403);                                // 2 couleurs, banque 3
        v.write8(0xFF9800 + 4 * 49, 0x80, 4);
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        const auto& L = v.frameLayout();
        check("2 couleurs : banque 3 → entrée 49",
              v.picture()[size_t(L.top) * v.pictureWidth() + L.left], falconArgb(0x80, 0, 0));
        ram[0] = 0;
    }
    {   // Bordure : couleur 0 de la palette ST en mode compatible.
        Videl v; program(v, kVga[9], Videl::Monitor::Vga);
        w16(v, 0x40, 0x0F00);
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        v.finishFrame();
        check("bordure gauche = couleur ST 0", v.picture()[0], 0xFFFF0000u);
    }
}

// Balayage : palette rejouée au pixel pendant le DE, mode latché au début du DE, pas de ligne
// selon le mode de chaque ligne. Vérité terrain : le faisceau est posé à la main au milieu du
// DE ; la position du changement est celle du compteur vidéo au même instant.
uint32_t falconArgb(int r, int g, int b) {
    auto ex = [](int c) { return uint32_t(c | (c >> 6)); };
    return 0xFF000000u | (ex(r) << 16) | (ex(g) << 8) | ex(b);
}
void setColor(Videl& v, unsigned i, int r, int g, int b) {
    v.write8(0xFF9800 + 4 * i, uint8_t(r), 4); v.write8(0xFF9801 + 4 * i, uint8_t(g), 4);
    v.write8(0xFF9803 + 4 * i, uint8_t(b), 4);
}

void testScan() {
    std::vector<uint8_t> ram(0x10000, 0);
    {   // Palette au milieu du DE : RGB 320 × 200 × 4 plans Falcon, RAM nulle (couleur 0).
        Videl v; program(v, kPal[1], Videl::Monitor::Rgb);
        int64_t beam = 0;
        v.setBeamClock([&] { return beam; });
        setColor(v, 0, 0xFC, 0, 0);
        v.beginFrame(kBusPal);
        const auto& t = v.frameTiming();
        const auto& L = v.frameLayout();
        auto at = [&](int y, int cyc) { return int64_t(t.dispStartLine + y) * t.cyclesPerLine + cyc; };
        beam = at(0, t.lineEndCycle); v.renderLine(0, ram.data(), ram.size());
        beam = at(1, t.lineEndCycle); v.renderLine(1, ram.data(), ram.size());
        beam = at(2, (t.lineStartCycle + t.lineEndCycle) / 2);
        // Pixel qui sort : 35 derrière celui dont DE est au faisceau en 4 plans (128 / 4 + 2, plus un ; cf. Videl::logPalette).
        constexpr int kLag = 35;
        const int cut = int(v.counter() - 2 * 160) * 2 - kLag;       // compteur en 4 plans : 2 pixels par octet
        setColor(v, 0, 0, 0xFC, 0);
        // Reprise d'état au milieu de la ligne : le journal voyage avec l'état.
        std::vector<uint8_t> blob;
        { auto sv = StateArchive::saver(blob); v.serialize(sv); }
        Videl w; w.setMonitor(Videl::Monitor::Rgb);
        { auto ld = StateArchive::loader(blob.data(), blob.size()); w.serialize(ld);
          check("balayage : état rechargé en pleine ligne", ld.ok() && ld.consumed(), 1); }
        beam = at(2, t.lineEndCycle);
        v.renderLine(2, ram.data(), ram.size());
        w.renderLine(2, ram.data(), ram.size());
        const uint32_t* row = v.picture().data() + size_t(L.top + 2) * v.pictureWidth();
        const uint32_t red = falconArgb(0xFC, 0, 0), green = falconArgb(0, 0xFC, 0);
        check("palette : coupure au pixel qui sort", cut > 100 - kLag && cut < 220 - kLag, 1);
        int first = -1;
        for (int x = 0; x < L.xsize; ++x)
            if (row[L.left + x] == green) { first = x; break; }
        // Le compteur avance par paquets de 4 octets (8 pixels en 4 plans).
        check("palette : premier pixel vert, dans le paquet du compteur", first >= cut && first < cut + 8, 1);
        check("palette : pixel avant la coupure rouge", row[L.left + cut - 1], red);
        check("palette : dernier pixel vert", row[L.left + L.xsize - 1], green);
        check("palette : ligne précédente intacte",
              v.picture()[size_t(L.top + 1) * v.pictureWidth() + L.left + L.xsize - 1], red);
        check("palette : reprise d'état, même ligne", w.picture() == v.picture(), 1);
        // Bordures latérales peintes à la fin de la trame, au pixel daté : la gauche de la
        // ligne 2 précède l'écriture, la droite la suit. Le journal voyage avec l'état.
        v.finishFrame();
        w.finishFrame();
        check("palette : bordure gauche, avant l'écriture", row[0], red);
        check("palette : bordure droite, après l'écriture", row[v.pictureWidth() - 1], green);
        check("palette : bordure droite de la ligne 1, avant", row[-1], red);
        check("palette : bordures, reprise d'état", w.picture() == v.picture(), 1);
        // Écriture avant le DE de la ligne 3 : toute la ligne.
        beam = at(3, t.lineStartCycle - 1);
        setColor(v, 0, 0, 0, 0xFC);
        beam = at(3, t.lineEndCycle); v.renderLine(3, ram.data(), ram.size());
        check("palette : écriture avant le DE, toute la ligne",
              v.picture()[size_t(L.top + 3) * v.pictureWidth() + L.left], falconArgb(0, 0, 0xFC));
        // Écriture juste après la fin du DE : les derniers pixels de la ligne sortent encore.
        beam = at(3, t.lineEndCycle + 2);
        setColor(v, 0, 0xFC, 0, 0);
        const uint32_t* tail = v.picture().data() + size_t(L.top + 3) * v.pictureWidth() + L.left;
        int turned = 0;
        for (int x = 0; x < L.xsize; ++x) turned += tail[x] == red;
        check("palette : écriture après le DE, derniers pixels", turned > 0 && turned < kLag, 1);
        check("palette : écriture après le DE, contigus à la fin", tail[L.xsize - turned] == red && tail[L.xsize - 1] == red, 1);
        beam = at(3, t.lineEndCycle + 60);
        setColor(v, 0, 0, 0xFC, 0);
        check("palette : écriture une fois la ligne sortie", tail[L.xsize - 1], red);
    }
    {   // Mode entre deux lignes : VGA 640 × 480 4 plans ($001A), passage en 8 plans au milieu
        // du DE de la ligne 1 : la ligne 1 reste en 4 plans, la 2 est en 8 plans, et son
        // adresse suit le pas de la ligne 1 (320 octets) ; la 3, celui de la 2 (640).
        Videl v; program(v, kVga[7], Videl::Monitor::Vga);
        int64_t beam = 0;
        v.setBeamClock([&] { return beam; });
        for (unsigned i = 0; i < 256; ++i) setColor(v, i, int(i & 0xFC), int((i << 2) & 0xFC), 0);
        ram[320] = 0x80;                               // ligne 1, 4 plans : pixel 0 = couleur 1
        ram[640] = 0x80; ram[640 + 14] = 0x80;         // ligne 2, 8 plans : pixel 0 = $81
        ram[1280 + 2] = 0x80;                          // ligne 3, 8 plans : pixel 0 = 2
        v.beginFrame(kBusPal);
        const auto& t = v.frameTiming();
        const auto& L = v.frameLayout();
        auto at = [&](int y, int cyc) { return int64_t(t.dispStartLine + y) * t.cyclesPerLine + cyc; };
        beam = at(0, t.lineEndCycle); v.renderLine(0, ram.data(), ram.size());
        beam = at(1, (t.lineStartCycle + t.lineEndCycle) / 2);
        w16(v, 0x66, 0x0010);
        w16(v, 0x10, 320);
        check("mode : compteur de la ligne en cours, mode latché",
              v.counter() > 320 && v.counter() < 640, 1);
        beam = at(1, t.lineEndCycle); v.renderLine(1, ram.data(), ram.size());
        check("mode : compteur après la ligne 1", v.counter(), 640);
        beam = at(2, t.lineEndCycle); v.renderLine(2, ram.data(), ram.size());
        w16(v, 0x0E, 16);                              // LOF pris à la fin de la ligne 3
        beam = at(3, t.lineEndCycle); v.renderLine(3, ram.data(), ram.size());
        auto px = [&](int y) { return v.picture()[size_t(L.top + y) * v.pictureWidth() + L.left]; };
        check("mode : ligne 1 en 4 plans", px(1), falconArgb(0, 4, 0));
        check("mode : ligne 2 en 8 plans", px(2), falconArgb(0x80, 4, 0));
        check("mode : ligne 3 au pas du mode 8 plans", px(3), falconArgb(0, 8, 0));
        // 16 mots de LOF ajoutés après la ligne 3.
        ram[1280 + 640 + 32 + 2] = 0x80;
        beam = at(4, t.lineEndCycle); v.renderLine(4, ram.data(), ram.size());
        check("mode : LOF à la fin de la ligne", px(4), falconArgb(0, 8, 0));
        std::fill(ram.begin(), ram.begin() + 0x1000, 0);
    }
    // Grille ligne à ligne : HHT et VMD écrits en cours de trame valent dès la ligne suivante
    // (startLine, appelée par la Machine à chaque frontière de ligne). RGB 320 × 200 × 4 plans
    // ($0022) : une ligne de 512 cycles, 4 horloges de 32 MHz par pixel, VMD = 0.
    {
        Videl v; program(v, kPal[1], Videl::Monitor::Rgb);
        int64_t beam = 0;
        v.setBeamClock([&] { return beam; });
        for (unsigned i = 0; i < 16; ++i) setColor(v, i, int(i * 16), 0x80, 0);
        for (int k = 0; k < 4; ++k) {                  // pixel i de chaque ligne : couleur i & 15
            unsigned word = 0;
            for (int bit = 0; bit < 16; ++bit)
                if ((bit >> k) & 1) word |= 0x8000u >> bit;
            for (int y = 0; y < 200; ++y)
                for (int g = 0; g < 20; ++g) {
                    ram[size_t(y * 160 + g * 8 + 2 * k)] = uint8_t(word >> 8);
                    ram[size_t(y * 160 + g * 8 + 2 * k + 1)] = uint8_t(word);
                }
        }
        v.beginFrame(kBusPal);
        const auto t = v.frameTiming();
        const auto& L = v.frameLayout();
        const int d0 = t.dispStartLine;
        const int H = d0 + 10, V = d0 + 20;            // HHT doublé, puis VMD $4
        int line = 1;
        auto runTo = [&](int last) {                   // lignes latchées jusqu'à `last`, rendues
            for (; line <= last; ++line) {
                v.startLine(line);
                const auto lt = v.lineTiming(line);
                if (line >= d0 && line < d0 + t.displayLines) {
                    beam = lt.start + lt.deEnd;
                    v.renderLine(line - d0, ram.data(), ram.size());
                }
            }
        };
        runTo(H - 1);
        check("grille : ligne de la trame", v.lineTiming(H - 1).cycles, t.cyclesPerLine);
        check("grille : début de ligne", v.lineTiming(H - 1).start, int64_t(H - 1) * t.cyclesPerLine);
        w16(v, 0x82, 0x1FE);                           // HHT : demi-ligne de 512 unités
        runTo(H + 1);
        const auto h = v.lineTiming(H);
        check("HHT : ligne suivante deux fois plus longue", h.cycles, 2 * t.cyclesPerLine);
        check("HHT : DE inchangé (HDB dans la première demi-ligne)", h.deStart, t.lineStartCycle);
        check("HHT : pixel inchangé", h.pixNum == h.pixDen, 1);
        check("HHT : ligne d'après décalée", v.lineTiming(H + 1).start, h.start + h.cycles);
        // Compteur vidéo et VFC au milieu du DE de la ligne H + 1, sur la grille latchée.
        const auto h1 = v.lineTiming(H + 1);
        beam = h1.start + (h1.deStart + h1.deEnd) / 2;
        const uint32_t c = v.counter();
        check("HHT : compteur dans la ligne H + 1", c > uint32_t(11 * 160) && c < uint32_t(12 * 160), 1);
        beam = h1.start + 10;
        check("HHT : VFC au début de la ligne H + 1", r16(v, 0xA0), 2 * (H + 1));
        beam = h.start + h.cycles / 2 + 10;            // seconde demi-ligne de la ligne longue
        check("HHT : VFC dans la seconde moitié de la ligne longue", r16(v, 0xA0), 2 * H + 1);
        check("HHT : HHC compté dans la demi-ligne longue", r16(v, 0x80), 10);
        // Image : la ligne longue garde ses pixels à leur place.
        const uint32_t* rowH = v.picture().data() + size_t(L.top + 10) * v.pictureWidth();
        const uint32_t* rowH0 = v.picture().data() + size_t(L.top + 9) * v.pictureWidth();
        check("HHT : image de la ligne longue", std::equal(rowH + L.left, rowH + L.left + L.xsize, rowH0 + L.left), 1);
        w16(v, 0x82, 0x0FE);
        runTo(V - 1);
        check("HHT : retour à la ligne de la trame", v.lineTiming(V - 1).cycles, t.cyclesPerLine);
        // Reprise d'état en pleine trame, puis la suite identique des deux côtés.
        std::vector<uint8_t> blob;
        { auto sv = StateArchive::saver(blob); v.serialize(sv); }
        Videl w; w.setMonitor(Videl::Monitor::Rgb);
        { auto ld = StateArchive::loader(blob.data(), blob.size()); w.serialize(ld);
          check("grille : état rechargé en pleine trame", ld.ok() && ld.consumed(), 1); }
        w.setBeamClock([&] { return beam; });
        w16(v, 0xC2, 0x0004);                          // VMD : 2 horloges par pixel
        w16(w, 0xC2, 0x0004);
        const int save = line;
        runTo(V + 1);
        std::swap(v, w);
        line = save;
        runTo(V + 1);
        std::swap(v, w);
        const auto vl = v.lineTiming(V);
        check("VMD : ligne de moitié", vl.cycles, t.cyclesPerLine / 2);
        check("VMD : pixel de moitié", vl.pixNum * 2 == vl.pixDen, 1);
        check("VMD : reprise d'état, même ligne", w.lineTiming(V).cycles == vl.cycles
              && w.lineTiming(V + 1).start == v.lineTiming(V + 1).start, 1);
        v.finishFrame();
        w.finishFrame();
        // La ligne V montre ses pixels deux par pixel de l'image : l'indice avance de 2 d'un
        // pixel au suivant ; elle déborde à gauche de la zone active (DE plus tôt) et laisse
        // la bordure après sa moitié.
        const uint32_t* row = v.picture().data() + size_t(L.top + 20) * v.pictureWidth();
        auto idxOf = [&](uint32_t c) { return int((c >> 16) & 0xFF) / 16; };
        bool step2 = true;
        for (int x = L.left; x < L.left + 140; ++x) step2 = step2 && ((idxOf(row[x]) + 2) & 15) == idxOf(row[x + 1]);
        check("VMD : deux pixels de la ligne par pixel de l'image", step2, 1);
        check("VMD : DE avancé dans la bordure gauche", row[L.left - 1] != row[0], 1);
        check("VMD : bordure après la moitié", row[L.left + 200], row[v.pictureWidth() - 1]);
        check("VMD : reprise d'état, même image", w.picture() == v.picture(), 1);
        std::fill(ram.begin(), ram.end(), 0);
    }
}

// Doublement posé puis retiré en cours de trame ($FF82C2 bit 0), comme Enraged (Avena et Digital Chaos) : cf.
// Videl::doubledFlags. Une paire relit la même adresse et ne vaut qu'un compte du Timer B.
void testDoubledLive() {
    std::vector<uint8_t> ram(0x10000, 0xFF);
    Videl v; program(v, kPal[1], Videl::Monitor::Rgb);
    int64_t beam = 0;
    v.setBeamClock([&] { return beam; });
    v.beginFrame(kBusPal);
    const auto t = v.frameTiming();
    const int d0 = t.dispStartLine;
    int line = 1;
    auto runTo = [&](Videl& x, int& ln, int last) {
        for (; ln <= last; ++ln) {
            x.startLine(ln);
            const auto lt = x.lineTiming(ln);
            if (ln >= d0 && ln < d0 + t.displayLines) {
                beam = lt.start + lt.deEnd;
                x.renderLine(ln - d0, ram.data(), ram.size());
            }
        }
    };
    const uint16_t vmd = uint16_t((v.read8(0xFF82C2) << 8) | v.read8(0xFF82C3));
    runTo(v, line, d0 - 1);
    w16(v, 0xC2, uint16_t(vmd | 1));
    check("doublement : ligne à venir, second de paire non compté", v.lineCounted(d0 + 1), 0);
    runTo(v, line, d0 + 18);                            // neuf paires, plus la première ligne de la dixième
    std::vector<uint8_t> saved;
    { auto a = StateArchive::saver(saved); v.serialize(a); }
    w16(v, 0xC2, vmd);
    runTo(v, line, d0 + 29);                            // la paire finit, puis dix lignes simples
    int counted = 0, shown = 0;
    for (int i = 0; i < 30; ++i) { counted += v.lineCounted(d0 + i); shown += v.lineDisplayed(d0 + i); }
    check("doublement : 30 lignes affichées", shown, 30);
    check("doublement : 10 paires et 10 lignes, 20 comptes", counted, 20);
    beam += 8;
    check("doublement : 20 lignes lues", v.counter(), 20 * 160);
    Videl w; program(w, kPal[1], Videl::Monitor::Rgb);
    w.setBeamClock([&] { return beam; });
    { auto a = StateArchive::loader(saved.data(), saved.size()); w.serialize(a);
      check("doublement : état relu", a.ok() && a.consumed(), 1); }
    w16(w, 0xC2, vmd);
    int lineW = d0 + 19;
    runTo(w, lineW, d0 + 29);
    beam += 8;
    check("doublement : reprise au milieu d'une paire", w.counter(), 20 * 160);
}

// Registres verticaux comparés au compteur, fenêtre visible et largeur lue de chaque ligne
// (Videl.cpp, « Registres verticaux ») : RGB 320 × 200 × 4 plans ($0022), RAM à $FF
// (couleur 15 partout), couleur 0 (bordure) rouge. VDE baissé puis rétabli en cours de
// trame, HBE et HBB d'une ligne, LWD d'une ligne, VBB baissé, VFT ; reprise d'état en
// pleine trame identique.
void testVerticalLive() {
    std::vector<uint8_t> ram(0x10000, 0xFF);
    Videl v; program(v, kPal[1], Videl::Monitor::Rgb);
    int64_t beam = 0;
    v.setBeamClock([&] { return beam; });
    setColor(v, 0, 0xFC, 0, 0);
    setColor(v, 15, 0, 0, 0xFC);
    v.beginFrame(kBusPal);
    const auto t = v.frameTiming();
    const auto L = v.frameLayout();
    const int d0 = t.dispStartLine;
    const uint32_t red = falconArgb(0xFC, 0, 0), blue = falconArgb(0, 0, 0xFC), black = 0xFF000000u;
    int line = 1;
    auto runTo = [&](Videl& x, int& ln, int last) {
        for (; ln <= last; ++ln) {
            x.startLine(ln);
            const auto lt = x.lineTiming(ln);
            if (ln >= d0 && ln < d0 + t.displayLines) {
                beam = lt.start + lt.deEnd;
                x.renderLine(ln - d0, ram.data(), ram.size());
            }
        }
    };
    runTo(v, line, d0 + 4);
    check("vertical : ligne affichée avant l'écriture", v.lineDisplayed(d0 + 4), 1);
    w16(v, 0xAA, uint16_t(kPal[1].vdb + 2 * 10));       // VDE : fin après 10 lignes
    runTo(v, line, d0 + 14);
    check("VDE : ligne 9 affichée", v.lineDisplayed(d0 + 9), 1);
    check("VDE : ligne 10 plus affichée", v.lineDisplayed(d0 + 10), 0);
    check("VDE : ligne 13 plus affichée", v.lineDisplayed(d0 + 13), 0);
    {   const auto lt = v.lineTiming(d0 + 14);
        beam = lt.start + (lt.deStart + lt.deEnd) / 2;
        check("VDE : compteur arrêté après la ligne 10", v.counter(), 10 * 160); }
    w16(v, 0xAA, uint16_t(kPal[1].vde));                // VDE rétabli
    // Ligne 30 : HBE + 8 unités ; ligne 31 : HBB − 8 ; ligne 32 : LWD de moitié.
    runTo(v, line, d0 + 29);
    check("VDE : affichage repris à la ligne 15", v.lineDisplayed(d0 + 15), 1);
    w16(v, 0x86, uint16_t(kPal[1].hbe + 8));
    runTo(v, line, d0 + 30);
    w16(v, 0x86, uint16_t(kPal[1].hbe));
    w16(v, 0x84, uint16_t(kPal[1].hbb - 8));
    runTo(v, line, d0 + 31);
    w16(v, 0x84, uint16_t(kPal[1].hbb));
    w16(v, 0x10, 40);
    runTo(v, line, d0 + 32);
    w16(v, 0x10, 80);
    // HDE inchangé : le DE garde sa durée et la lecture continue, seul le cumul suit LWD (Videl::deWords).
    check("LWD : pixels de la ligne", v.lineTiming(d0 + 32).pixels, 320);
    {   const auto a = v.lineTiming(d0 + 32);
        check("LWD : DE entier", std::abs((a.deEnd - a.deStart) - (t.lineEndCycle - t.lineStartCycle)) <= 2, 1); }
    runTo(v, line, d0 + 33);                            // 29 lignes lues, dont une de 80 octets de pas
    check("LWD : cumul de la largeur programmée", v.counter(), 28 * 160 + 80);
    runTo(v, line, d0 + 99);
    // VFT : trame de 250 lignes au lieu de 313 ; écrit trop bas, la trame finit avec la ligne.
    w16(v, 0xA2, 2 * 250 - 1);
    check("VFT : lignes de la trame en direct", v.liveLinesPerFrame(d0 + 99), 250);
    w16(v, 0xA2, 0x0001);
    check("VFT : trame finie avec la ligne en cours", v.liveLinesPerFrame(d0 + 99), d0 + 100);
    w16(v, 0xA2, uint16_t(kPal[1].vft));
    check("VFT : rétabli", v.liveLinesPerFrame(d0 + 99), t.linesPerFrame);
    // Reprise d'état en pleine trame, puis VBB baissé à la ligne 150 des deux côtés.
    std::vector<uint8_t> blob;
    { auto sv = StateArchive::saver(blob); v.serialize(sv); }
    Videl w; w.setMonitor(Videl::Monitor::Rgb);
    { auto ld = StateArchive::loader(blob.data(), blob.size()); w.serialize(ld);
      check("vertical : état rechargé en pleine trame", ld.ok() && ld.consumed(), 1); }
    w.setBeamClock([&] { return beam; });
    for (Videl* x : {&v, &w}) {
        int ln = line;
        w16(*x, 0xA4, uint16_t(2 * (d0 + 150)));
        runTo(*x, ln, t.linesPerFrame - 1);
        x->finishFrame();
    }
    check("vertical : reprise d'état, même image", w.picture() == v.picture(), 1);
    auto row = [&](int y) { return v.picture().data() + size_t(L.top + y) * v.pictureWidth(); };
    check("VDE : ligne 9 dessinée", row(9)[L.left + 10], blue);
    check("VDE : ligne 10 en bordure", row(10)[L.left + 10], red);
    check("VDE : ligne 14 en bordure", row(14)[L.left + L.xsize - 1], red);
    // Le compteur s'est arrêté : la ligne 15 lit ce qu'aurait lu la ligne 10.
    check("VDE : ligne 15 dessinée", row(15)[L.left + 10], blue);
    {   const uint32_t* r = row(30);
        int x = 0;
        while (x < L.width && r[x] == black) ++x;
        check("HBE : bord gauche de la ligne noirci", x > 0 && x < L.left, 1);
        check("HBE : ligne voisine intacte", row(29)[0], red); }
    {   const uint32_t* r = row(31);
        int x = L.width;
        while (x > 0 && r[x - 1] == black) --x;
        check("HBB : bord droit de la ligne noirci", x < L.width && x > L.left + L.xsize, 1);
        check("HBB : ligne voisine intacte", row(32)[L.width - 1], red); }
    check("LWD : première moitié dessinée", row(32)[L.left + 150], blue);
    check("LWD : seconde moitié lue à la suite", row(32)[L.left + 170], blue);
    check("LWD : ligne suivante entière", row(33)[L.left + 300], blue);
    check("VBB : ligne 149 dessinée", row(149)[L.left + 10], blue);
    check("VBB : ligne 150 effacée", row(150)[L.left + 10], black);
    check("VBB : bordure basse effacée", v.picture()[size_t(L.height - 1) * v.pictureWidth()], black);
}

// Bordures haute et basse ligne par ligne : une écriture de la couleur 0 dans la bordure
// haute coupe la bordure à son pixel ; la bordure basse prend les écritures suivantes.
void testBorders() {
    std::vector<uint8_t> ram(0x10000, 0);
    const uint32_t red = falconArgb(0xFC, 0, 0), green = falconArgb(0, 0xFC, 0),
                   blue = falconArgb(0, 0, 0xFC);
    {   // RGB 320 × 200 × 4 plans Falcon ($0022) : 40 lignes de bordure haute.
        Videl v; program(v, kPal[1], Videl::Monitor::Rgb);
        int64_t beam = 0;
        v.setBeamClock([&] { return beam; });
        setColor(v, 0, 0xFC, 0, 0);
        v.beginFrame(kBusPal);
        const auto& t = v.frameTiming();
        const auto& L = v.frameLayout();
        const int W = v.pictureWidth();
        auto at = [&](int line, int cyc) { return int64_t(line) * t.cyclesPerLine + cyc; };
        // Au milieu de la 20e ligne avant le DE, à la position du pixel 160 de la zone.
        const int cutLine = t.dispStartLine - 20;
        beam = at(cutLine, (t.lineStartCycle + t.lineEndCycle) / 2);
        setColor(v, 0, 0, 0xFC, 0);
        for (int y = 0; y < t.displayLines; ++y) {
            beam = at(t.dispStartLine + y, t.lineEndCycle);
            v.renderLine(y, ram.data(), ram.size());
        }
        beam = at(t.dispStartLine + t.displayLines + 10, 0);    // bordure basse, rangée 10
        setColor(v, 0, 0, 0, 0xFC);
        v.finishFrame();
        const auto px = [&](int r, int x) { return v.picture()[size_t(r) * W + x]; };
        const int cutRow = L.top - 20;
        check("bordure haute : avant l'écriture", px(cutRow - 1, W - 1), red);
        check("bordure haute : rangée coupée, gauche", px(cutRow, 0), red);
        check("bordure haute : rangée coupée, droite", px(cutRow, W - 1), green);
        int cut = -1;
        for (int x = 0; x < W; ++x) if (px(cutRow, x) == green) { cut = x; break; }
        // 4 plans : le pixel sort 35 pixels après DE (cf. Videl::logPalette).
        check("bordure haute : coupure au pixel qui sort", cut, L.left + L.xsize / 2 - 35);
        check("bordure haute : après l'écriture", px(cutRow + 1, 0), green);
        check("zone active : couleur 0 du DE", px(L.top, L.left), green);
        check("bordure gauche, zone active", px(L.top + 5, 0), green);
        check("bordure basse : avant l'écriture", px(L.top + L.ysize + 9, W - 1), green);
        check("bordure basse : rangée de l'écriture, fin", px(L.top + L.ysize + 10, W - 1), blue);
        check("bordure basse : après l'écriture", px(L.top + L.ysize + 11, 0), blue);
        // Trame suivante : la couleur de départ est la dernière écrite.
        v.beginFrame(kBusPal);
        v.finishFrame();
        check("trame suivante : bordure haute", px(0, 0), blue);
    }
    {   // Banque Falcon (SPSHIFT bits 3-0) : pixels dans la banque 2, bordure à l'entrée 0.
        Videl v; program(v, kPal[1], Videl::Monitor::Rgb);
        setColor(v, 0, 0xFC, 0, 0);
        setColor(v, 32, 0, 0xFC, 0);
        setColor(v, 33, 0, 0, 0xFC);
        w16(v, 0x66, 0x0002);
        ram[0] = 0x80;                                          // pixel 0 = indice 1
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        v.finishFrame();
        const auto& L = v.frameLayout();
        const uint32_t* row = v.picture().data() + size_t(L.top) * v.pictureWidth();
        check("banque 2 : indice 1 = entrée 33", row[L.left], blue);
        check("banque 2 : indice 0 = entrée 32", row[L.left + 1], green);
        check("banque 2 : bordure = entrée 0", row[0], red);
        ram[0] = 0;
    }
    {   // Moniteur mono en true color : la broche 4 porte le bit 5 de chaque pixel.
        Videl v; program(v, kMono, Videl::Monitor::Mono);
        w16(v, 0x66, 0x0100);
        ram[0] = 0x00; ram[1] = 0x20;                           // pixel 0 : bit 5
        ram[2] = 0xFF; ram[3] = 0xDF;                           // pixel 1 : tout sauf le bit 5
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        check("mono true color : bit 5 = blanc", v.picture()[0], 0xFFFFFFFFu);
        check("mono true color : sans bit 5 = noir", v.picture()[1], 0xFF000000u);
        ram[0] = ram[1] = ram[2] = ram[3] = 0;
    }
    {   // Synchro externe : registres relus ; horloge externe sans genlock = image noire.
        Videl v; program(v, kPal[1], Videl::Monitor::Rgb);
        w16(v, 0x66, 0x0060);
        check("SPSHIFT bits 5-6 relus", r16(v, 0x66), 0x0060);
        check("SPSHIFT bits 5-6 : 4 plans Falcon", v.bpp(), 4);
        setColor(v, 0, 0xFC, 0, 0);
        w8(v, 0x0A, 0x03);
        check("$FF820A bit 0 relu", v.read8(0xFF820A), 0x03);
        v.beginFrame(kBusPal);
        v.renderLine(0, ram.data(), ram.size());
        v.finishFrame();
        const auto& pic = v.picture();
        check("horloge externe absente : image noire",
              std::all_of(pic.begin(), pic.end(), [](uint32_t c) { return c == 0xFF000000u; }), 1);
        w8(v, 0x0A, 0x02);
        v.beginFrame(kBusPal);
        v.finishFrame();
        check("horloge interne : bordure revenue", v.picture()[0], red);
    }
    {   // True color sur VGA avec VMD bits 3-2 = 00 (« 124 Beers Later ») : pixels de deux
        // horloges, ligne VGA de 31,5 kHz ; VMD bit 3 : une horloge, 640 pixels.
        Videl v; program(v, kVga[4], Videl::Monitor::Vga);    // $0014, VMD $4
        const double tos = v.timing(kBusPal, 0).lineHz;
        w16(v, 0xC2, 0x0001);
        check("VGA true color VMD $1 : 2 horloges par pixel", v.cyclesPerPixel(), 2);
        checkRange("VGA true color VMD $1 : ligne (kHz)", v.timing(kBusPal, 0).lineHz / 1000, 31.3, 31.6);
        check("VGA true color VMD $1 : même ligne que TOS", int(v.timing(kBusPal, 0).lineHz), int(tos));
        w16(v, 0xC2, 0x0009);
        w16(v, 0x82, 0x018E);                                  // HHT de « 124 Beers Later »
        check("VGA true color VMD $9 : 1 horloge par pixel", v.cyclesPerPixel(), 1);
        checkRange("VGA true color VMD $9, HHT $18E : ligne (kHz)", v.timing(kBusPal, 0).lineHz / 1000, 31.3, 31.6);
    }
    {   // VCO bit 8 à 0 (modes compatibles ST sur RGB, $0A2) : bordure gauche + 64 horloges.
        Videl v; program(v, kPal[10], Videl::Monitor::Rgb);
        const auto L = v.layout();
        check("VCO bit 8 à 0 : bordures ST basse RGB", L.left * 1000 + L.right, 44 * 1000 + 56);
        w16(v, 0xC0, 0x0181);
        const auto L8 = v.layout();
        check("VCO bit 8 à 1 : bordures", L8.left * 1000 + L8.right, 28 * 1000 + 72);
    }
}

void testSerialize() {
    Videl a; program(a, kPal[1], Videl::Monitor::Rgb);
    std::vector<uint8_t> blob;
    auto s = StateArchive::saver(blob);
    a.serialize(s);
    Videl b;
    auto l = StateArchive::loader(blob.data(), blob.size());
    b.serialize(l);
    check("état rechargé", l.ok() && l.consumed(), 1);
    check("état : HHT", r16(b, 0x82), 0x00fe);
    check("état : géométrie", b.layout().width, a.layout().width);

    // Lot K : la trame verrouillée et l'image voyagent avec l'état (une reprise en pleine
    // trame lit le compteur et rend les lignes suivantes sur la même trame) ; une image
    // forgée plus large que la présentation est refusée.
    std::vector<uint8_t> ram(1u << 20, 0x55);
    Videl c; program(c, kVga[9], Videl::Monitor::Vga);
    c.beginFrame(kBusPal);
    c.renderLine(0, ram.data(), ram.size());
    std::vector<uint8_t> frame;
    { auto sv = StateArchive::saver(frame); c.serialize(sv); }
    Videl d;
    auto ld = StateArchive::loader(frame.data(), frame.size());
    d.serialize(ld);
    check("trame : état rechargé", ld.ok() && ld.consumed(), 1);
    check("trame : image non vide", c.picture().empty(), 0);
    check("trame : image identique", d.picture() == c.picture(), 1);
    check("trame : cadence verrouillée", d.frameTiming().cyclesPerLine, c.frameTiming().cyclesPerLine);
    check("trame : bordure gauche", d.frameLayout().left, c.frameLayout().left);
    std::vector<uint8_t> forged = frame;
    const std::size_t picBytes = c.picture().size() * 4;
    const std::size_t wAt = forged.size() - picBytes - 12;   // picW_, picH_, longueur, pixels
    const int32_t wide = Videl::kMaxWidth + 1;
    std::memcpy(forged.data() + wAt, &wide, 4);
    Videl e;
    auto lf = StateArchive::loader(forged.data(), forged.size());
    e.serialize(lf);
    check("trame : image forgée refusée", lf.ok(), 0);
}

void testFraming() {
    Bus bus;
    bus.machine = MachineType::Falcon;
    bus.ram.assign(1u << 20, 0);
    Shifter sh(bus);
    Videl& v = bus.videl();
    neost::FramingLatch latch;

    program(v, kPal[1], Videl::Monitor::Rgb);
    sh.beginFrame();
    sh.finishFrame();
    const auto crop = neost::stContentRegion(sh, latch);
    check("cadrage RGB : bordures asymétriques", sh.activeLeft() != sh.width() - sh.activeLeft() - sh.activeWidth(), 1);
    check("cadrage RGB : début horizontal du DE", crop.x, sh.activeLeft());
    check("cadrage RGB : largeur active", crop.w, 320);
    check("cadrage RGB : début vertical du DE", crop.y, sh.activeTop());
    check("cadrage RGB : hauteur active", crop.h, sh.activeHeight());
    sh.beginFrame();
    w16(v, 0x88, uint16_t(kPal[1].hdb - 8));
    v.startLine(v.frameTiming().dispStartLine);
    sh.renderLine(0);
    sh.finishFrame();
    const auto shifted = neost::stContentRegion(sh, latch);
    check("cadrage RGB : inclut la ligne décalée à gauche", shifted.x < crop.x, 1);
    check("cadrage RGB : conserve la limite droite de l'image", shifted.x + shifted.w, crop.x + crop.w);
    check("cadrage RGB : origine de la souris inchangée", sh.activeLeft(), crop.x);

    Entry doubled = kVga[4];
    doubled.mode |= VERTICAL;
    program(v, doubled, Videl::Monitor::Vga);
    sh.beginFrame();
    sh.finishFrame();
    check("cadrage VGA : lignes doublées", sh.videlRowUnits(), 2);
    check("cadrage VGA : diviseur horizontal", sh.videlColumnUnits(), 2);
    program(v, kVga[4], Videl::Monitor::Vga);
    sh.beginFrame();
    check("cadrage VGA : hauteur précédente pendant la transition", sh.videlRowUnits(), 2);

    std::vector<uint8_t> blob;
    { auto ar = StateArchive::saver(blob); sh.serializeVidelFrame(ar, true); }
    Shifter restored(bus);
    auto ar = StateArchive::loader(blob.data(), blob.size());
    restored.serializeVidelFrame(ar, true);
    check("cadrage VGA : état de transition chargé", ar.ok() && ar.consumed(), 1);
    check("cadrage VGA : aspect préservé dans l'état", restored.videlRowUnits(), 2);
    sh.finishFrame();
    check("cadrage VGA : hauteur mise à jour à la fin de la trame", sh.videlRowUnits(), 1);

    program(v, kVga[5], Videl::Monitor::Vga);
    w16(v, 0x10, 20);  // 320 pixels dans une trame cadencée à une horloge par pixel
    w16(v, 0x88, 0x0053);  // DE raccourci d’autant : HDB 168 unités plus tard, HDE inchangé
    w16(v, 0x84, 0x16);
    w16(v, 0x86, 0x50);
    sh.beginFrame();
    sh.finishFrame();
    int sx = 0, sy = 0;
    neost::displayScale(sh, sx, sy);
    check("cadrage VGA : largeur du tampon étroit", sh.width(), 320);
    check("cadrage VGA : pixel étroit malgré le petit tampon", sx, 1);
}

// Le rideau reste en place quand le programme ne réécrit ses bornes qu'une trame sur deux.
void testVerticalCurtain(int per) {
    Videl v;
    program(v, kPal[1], Videl::Monitor::Rgb);
    std::vector<uint8_t> ram(0x10000, 0xFF);
    setColor(v, 15, 0, 0, 0xFC);
    if (per == 4) w16(v, 0xC2, 1);
    for (int pass = 0; pass < 3; ++pass) {
        if (pass == 2) w16(v, 0xA6, 0x7FF);  // VBE négatif
        v.beginFrame(kBusPal);
        const auto t = v.frameTiming();
        const auto L = v.frameLayout();
        if (!pass) {
            w16(v, 0xA6, uint16_t(kPal[1].vdb + per * 20));
            w16(v, 0xA4, uint16_t(kPal[1].vdb + per * 75));
        }
        for (int line = 1; line < t.linesPerFrame; ++line) {
            v.startLine(line);
            const int y = line - t.dispStartLine;
            if (y >= 0 && y < t.displayLines) v.renderLine(y, ram.data(), ram.size());
        }
        v.finishFrame();
        auto pixel = [&](int y) { return v.picture()[size_t(L.top + y) * v.pictureWidth() + L.left + 10]; };
        const auto blue = falconArgb(0, 0, 0xFC);
        check("rideau : avant VBE", pixel(19), pass == 2 ? blue : 0xFF000000u);
        check("rideau : depuis VBE", pixel(20), blue);
        check("rideau : avant VBB", pixel(74), blue);
        check("rideau : depuis VBB", pixel(75), 0xFF000000u);
        check("rideau : DE toujours actif sous le noir", v.lineDisplayed(t.dispStartLine + 75), 1);
    }
}

}  // namespace

int testVidel() {
    g_failures = 0;
    testModes();
    testGeometry();
    testRegisters();
    testCounter();
    testRamSharing();
    testRender();
    testScan();
    testDoubledLive();
    testVerticalLive();
    testVerticalCurtain(2);
    testVerticalCurtain(4);
    testBorders();
    testSerialize();
    testFraming();
    return g_failures;
}
