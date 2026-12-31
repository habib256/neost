#!/usr/bin/env python3
"""Banc des modes du VIDEL : chaque mode est posé par un programme AUTO, puis l'image est
comparée à la vérité terrain (le contenu écrit en mémoire et la palette programmée).

Pour chaque mode : un programme AUTO sur une disquette FAT12 générée appelle
Setscreen(écran, écran, 3, mode) ([B] Falcon030 Toolkit v1.1 Video.2 : « If you pass a 3
in the rez word and a modecode in the mode word, SetScreen will set that mode »), puis
VsetRGB, copie une image connue à $300000 et boucle. NeoST la capture ; la zone active
est retrouvée dans la capture et comparée pixel à pixel à l'image attendue : barres
d'indices pour les modes à palette, dégradé RGB565 pour le mode 16 bits. La taille de
l'image (bordures comprises) est imprimée pour chaque mode.

EmuTOS 512 Kio (libre, roms/etos512us.img) est toujours testé ; TOS 4.04 (privé) l'est
s'il est présent. --hatari confronte la même scène à l'oracle Hatari (local, optionnel) :
même recherche de la zone active, échelle de l'image d'Hatari comprise.
"""
import argparse
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from compare_screenshot import _read_ppm
from run_libretro import write_floppy

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
HATARI = ROOT / "extern" / "hatari" / "build" / "src" / "hatari"
SCREEN = 0x300000
MARK = 0x80000

# (mode Vsetmode, moniteur, largeur, hauteur, bits par pixel, palette STE ?)
# Bits du mode : [B] Toolkit v1.1 Video.2-3 ; dimensions : EmuTOS bios/videl.c
# determine_width/vgetsize @ 05285e5 ([C]). Palette STE : modes 4 couleurs et ST basse
# ([C] EmuTOS use_ste_palette).
MODES = [
    (0x001A, "vga", 640, 480, 4, False),
    (0x0013, "vga", 320, 480, 8, False),
    (0x001B, "vga", 640, 480, 8, False),
    (0x0014, "vga", 320, 480, 16, False),
    (0x0018, "vga", 640, 480, 1, False),
    (0x0119, "vga", 640, 240, 2, True),
    (0x0134, "vga", 320, 240, 16, False),
    (0x0192, "vga", 320, 200, 4, True),
    (0x0022, "rgb", 320, 200, 4, False),
    (0x0023, "rgb", 320, 200, 8, False),
    (0x0024, "rgb", 320, 200, 16, False),
    (0x002A, "rgb", 640, 200, 4, False),
    (0x0064, "rgb", 384, 240, 16, False),
    (0x006B, "rgb", 768, 240, 8, False),
    (0x012A, "rgb", 640, 400, 4, False),
    (0x00A2, "rgb", 320, 200, 4, True),
    (0x0028, "rgb", 640, 200, 1, False),
    (0x0022, "tv", 320, 200, 4, False),
]
QUICK = {0x001A, 0x0014, 0x0119, 0x0192, 0x0022, 0x0064, 0x012A, 0x0028}
# Bordures horizontales (gauche, droite) relevées au lot A le 2026-12-04 (échelon snapshot :
# ce que le modèle rendait, pas une mesure sur un Falcon) ; les deux ROM donnent les mêmes.
# Fréquence de trame : VGA 60 Hz ; RGB et TV 50 ou 60 Hz selon le bit PAL que Vsetmode
# recopie du mode courant ([C] EmuTOS vfixmode).
# Plans Falcon (2026-12-28) : 2 pixels plus à droite que le VTG Cook Book d'Atari, 18 pixels entre plans et couleurs
# directes ([A] captures RGB du Falcon de redpixel, 256 couleurs, cf. Videl::layout). [F] Même écart supposé à 2, 4 et 16 couleurs.
BORDERS = {("vga", 0x001A): (0, 0), ("vga", 0x0119): (16, 16), ("vga", 0x0192): (8, 8),
           ("rgb", 0x0022): (40, 58), ("rgb", 0x002A): (80, 120), ("rgb", 0x0064): (8, 26),
           ("rgb", 0x006B): (16, 56), ("rgb", 0x00A2): (44, 56), ("rgb", 0x0028): (82, 118),
           ("tv", 0x0022): (40, 58)}
# 59 : NTSC à 59,94 Hz arrondi par défaut dans « @ NN Hz » selon le mode.
# Tables PAL de TOS 4.04 (RGB et TV à 50 Hz, NVRAM d'usine PAL) : HBB de la seconde
# demi-ligne différent, bordure droite plus large de 1 à 2 pixels (relevé du 2026-12-04).
# $00A2 (ST basse compatible, VCO $081, bit 8 à 0) : 44 + 320 + 56 depuis le terme du bit 8
# de VCO ([D] Falcon_MiSTer @ 03d7ec28, cf. Videl::layout) ; 28 + 320 + 72 avant.
BORDERS_PAL = {("rgb", 0x0022): (40, 60), ("rgb", 0x002A): (80, 121), ("rgb", 0x0064): (8, 28),
               ("rgb", 0x006B): (16, 57), ("rgb", 0x00A2): (44, 56), ("rgb", 0x0028): (82, 119),
               ("tv", 0x0022): (40, 60)}
RATES = {"vga": {60}, "rgb": {50, 59, 60}, "tv": {50, 59, 60}}


def palette_rgb(i):
    return ((i * 37 + 24) & 0xFF, (i * 91 + 64) & 0xFF, (i * 151 + 128) & 0xFF)


def expand6(c):
    c &= 0xFC
    return c | (c >> 6)


def ste_expand(c):
    # EmuTOS falc2ste puis le CNA du STE (même conversion que NeoST et Hatari).
    s = ((c >> 1) & 8) | ((c >> 5) & 7)
    v = ((s & 7) << 1) | ((s & 8) >> 3)
    return v | (v << 4)


def index_at(x, y, bpp):
    return ((x >> 3) + (y >> 3)) % (1 << bpp)


def tc_at(x, y, w, h):
    r = x * 31 // max(1, w - 1)
    g = y * 63 // max(1, h - 1)
    b = ((x + y) >> 2) & 31
    return (r << 11) | (g << 5) | b


def expected(x, y, w, h, bpp, ste):
    if bpp == 16:
        p = tc_at(x, y, w, h)
        r, g, b = p >> 11, (p >> 5) & 63, p & 31
        return ((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2))
    rgb = palette_rgb(index_at(x, y, bpp))
    return tuple(ste_expand(c) for c in rgb) if ste else tuple(expand6(c) for c in rgb)


def image_bytes(w, h, bpp):
    out = bytearray()
    if bpp == 16:
        for y in range(h):
            for x in range(w):
                out += struct.pack(">H", tc_at(x, y, w, h))
        return bytes(out)
    for y in range(h):
        for g in range(0, w, 16):
            planes = [0] * bpp
            for bit in range(16):
                c = index_at(g + bit, y, bpp)
                for k in range(bpp):
                    if (c >> k) & 1:
                        planes[k] |= 0x8000 >> bit
            for p in planes:
                out += struct.pack(">H", p)
    return bytes(out)


def program(mode, w, h, bpp):
    """Programme AUTO : Setscreen(rez 3), VsetRGB, copie de l'image, témoin, boucle."""
    count = 16 if bpp <= 4 else 256
    image = image_bytes(w, h, bpp)
    pal = b"".join(struct.pack(">I", (r << 16) | (g << 8) | b)
                   for r, g, b in (palette_rgb(i) for i in range(count)))
    code = []
    def w16(*ws):
        code.extend(ws)
    w16(0x3F3C, mode)                                 # move.w #mode,-(sp)
    w16(0x3F3C, 3)                                    # move.w #3,-(sp)
    w16(0x2F3C, SCREEN >> 16, SCREEN & 0xFFFF)        # move.l #ecran,-(sp)
    w16(0x2F3C, SCREEN >> 16, SCREEN & 0xFFFF)
    w16(0x3F3C, 5, 0x4E4E, 0x4FEF, 14)                # Setscreen ; lea 14(sp),sp
    pea_at = len(code)
    w16(0x487A, 0)                                    # pea palette(pc)
    w16(0x3F3C, count, 0x4267, 0x3F3C, 93, 0x4E4E, 0x4FEF, 10)   # VsetRGB(0, n, palette)
    lea_at = len(code)
    w16(0x41FA, 0)                                    # lea image(pc),a0
    w16(0x227C, SCREEN >> 16, SCREEN & 0xFFFF)        # movea.l #ecran,a1
    longs = (len(image) + 3) // 4
    w16(0x203C, longs >> 16, longs & 0xFFFF)          # move.l #n,d0
    w16(0x22D8, 0x5380, 0x66FA)                       # copie : move.l (a0)+,(a1)+ ; subq ; bne
    w16(0x23FC, 0x5649, 0x444C, MARK >> 16, MARK & 0xFFFF)   # move.l #'VIDL',MARK
    w16(0x60FE)                                       # bra.s *
    text_len = 2 * len(code)
    pal_off = text_len
    img_off = pal_off + len(pal)
    code[pea_at + 1] = (pal_off - 2 * (pea_at + 1)) & 0xFFFF
    code[lea_at + 1] = (img_off - 2 * (lea_at + 1)) & 0xFFFF
    text = b"".join(struct.pack(">H", x & 0xFFFF) for x in code) + pal + image + bytes(4)
    head = struct.pack(">HIIIIIIH", 0x601A, len(text), 0, 0, 0, 0, 0, 0)
    return head + text + bytes(4)


# --- Balayage : palette au milieu d'une ligne, mode changé entre deux lignes ----------------
# Mode RGB $0022 (320 × 200, 4 plans Falcon). Le programme, en superviseur et IPL 7, se
# synchronise sur le compteur vidéo $FF8205/07/09 ([B] Toolkit v1.1 Hardware : compteur
# lisible ; lu par movep.l, octet haut d'abord). À chaque trame :
#   a. attend le compteur = base (bordure haute), pose la couleur Falcon 0 = rouge ;
#   b. attend base + R_LINE × 160 + R_BYTE (milieu de la ligne R_LINE), pose la couleur 0 =
#      vert : la ligne R_LINE change de couleur au pixel 2 × R_BYTE (4 plans : 2 pixels par
#      octet), au retard de la boucle près ;
#   c. attend base + M_LINE × 160 (fin du DE de la ligne M_LINE − 1, compteur sur la ligne
#      suivante), passe en 8 plans (SPSHIFT $0010, LWD 160 mots) : les lignes ≥ M_LINE sont
#      lues en 8 plans, au pas de 320 octets ;
#   d. attend la fin de la dernière ligne, revient en 4 plans (LWD 80) dans la bordure basse.
# Bordures, peintes au pixel daté : la haute est rouge (écrite en a., avant elle), la basse
# verte ; sur la ligne R_LINE, la bordure gauche est rouge et la droite verte.
# Vérité terrain : l'image écrite (4 plans puis 8 plans), la palette, et la coupure de la
# ligne R_LINE. [F] Tolérance de la coupure : RASTER_TOL pixels (latence de la boucle d'attente) après le pixel
# qui sort quand le compteur atteint R_BYTE, RASTER_LAG derrière lui : 35 en 4 plans (cf. Videl::logPalette).
RASTER_MODE, RASTER_W, RASTER_H = 0x0022, 320, 200
R_LINE, R_BYTE, M_LINE = 50, 80, 120
RASTER_TOL = 48
RASTER_LAG = 35
RED, GREEN = (0xFC, 0, 0), (0, 0xFC, 0)


def raster_index(x, y):
    """Indice attendu : 4 plans au-dessus de M_LINE (ligne R_LINE nulle), 8 plans dessous."""
    if y == R_LINE:
        return 0
    if y < M_LINE:
        return ((x >> 3) + (y >> 3)) % 16
    return ((x >> 2) * 7 + y) % 256


def raster_image():
    out = bytearray()
    for y in range(RASTER_H):
        bpp = 4 if y < M_LINE else 8
        for g in range(0, RASTER_W, 16):
            planes = [0] * bpp
            for bit in range(16):
                c = raster_index(g + bit, y)
                for k in range(bpp):
                    if (c >> k) & 1:
                        planes[k] |= 0x8000 >> bit
            out += b"".join(struct.pack(">H", q) for q in planes)
    return bytes(out)


def raster_color(i, color0):
    rgb = color0 if i == 0 else palette_rgb(i)
    return tuple(expand6(c) for c in rgb)


def raster_program():
    image = raster_image()
    pal = b"".join(struct.pack(">I", (r << 24) | (g << 16) | b)
                   for r, g, b in (RED if i == 0 else palette_rgb(i) for i in range(256)))
    code = []
    def w16(*ws):
        code.extend(ws)
    def falcon_long(rgb):
        r, g, b = rgb
        v = (r << 24) | (g << 16) | b
        return v >> 16, v & 0xFFFF
    def wait(target, op):
        # movep.l 0(a0),d0 ; cmp.l #cible,d0 ; b<op>.s boucle (octets du compteur dans d0[31:8])
        w16(0x0148, 0x0000, 0xB0BC, (target << 8) >> 16, (target << 8) & 0xFFFF, op)
    w16(0x3F3C, RASTER_MODE, 0x3F3C, 3)               # Setscreen(ecran, ecran, 3, mode)
    w16(0x2F3C, SCREEN >> 16, SCREEN & 0xFFFF, 0x2F3C, SCREEN >> 16, SCREEN & 0xFFFF)
    w16(0x3F3C, 5, 0x4E4E, 0x4FEF, 14)
    w16(0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F)       # Super(0)
    w16(0x46FC, 0x2700)                               # move.w #$2700,sr
    pal_at = len(code)
    w16(0x41FA, 0)                                    # lea palette(pc),a0
    w16(0x43F8, 0x9800, 0x303C, 255, 0x22D8, 0x51C8, 0xFFFC)   # 256 couleurs Falcon
    img_at = len(code)
    w16(0x41FA, 0)                                    # lea image(pc),a0
    w16(0x227C, SCREEN >> 16, SCREEN & 0xFFFF)        # movea.l #ecran,a1
    longs = len(image) // 4
    w16(0x203C, longs >> 16, longs & 0xFFFF, 0x22D8, 0x5380, 0x66FA)
    w16(0x23FC, 0x5649, 0x444C, MARK >> 16, MARK & 0xFFFF)   # témoin 'VIDL'
    w16(0x41F8, 0x8205)                               # lea $FFFF8205.w,a0
    top = len(code)
    wait(SCREEN, 0x66F4)                              # a. compteur = base (bne)
    w16(0x21FC, *falcon_long(RED), 0x9800)
    wait(SCREEN + R_LINE * 160 + R_BYTE, 0x65F4)      # b. (bcs)
    w16(0x21FC, *falcon_long(GREEN), 0x9800)
    wait(SCREEN + M_LINE * 160, 0x65F4)               # c.
    w16(0x31FC, 0x0010, 0x8266, 0x31FC, 160, 0x8210)
    wait(SCREEN + M_LINE * 160 + (RASTER_H - M_LINE) * 320, 0x65F4)   # d.
    w16(0x31FC, 0x0000, 0x8266, 0x31FC, 80, 0x8210)
    w16(0x6000, (2 * (top - len(code) - 1)) & 0xFFFF) # bra top
    text_len = 2 * len(code)
    code[pal_at + 1] = (text_len - 2 * (pal_at + 1)) & 0xFFFF
    code[img_at + 1] = (text_len + len(pal) - 2 * (img_at + 1)) & 0xFFFF
    text = b"".join(struct.pack(">H", x & 0xFFFF) for x in code) + pal + image + bytes(4)
    head = struct.pack(">HIIIIIIH", 0x601A, len(text), 0, 0, 0, 0, 0, 0)
    return head + text + bytes(4)


def check_raster(path):
    """Rend (succès, description) : zone active, lignes hors R_LINE au pixel, coupure."""
    W, H, px = _read_ppm(path)
    def at(x, y):
        i = (y * W + x) * 3
        return tuple(px[i:i + 3])
    def want(x, y):
        return raster_color(raster_index(x, y), RED if y < R_LINE else GREEN)
    probes = [(0, 0), (RASTER_W - 1, 0), (5, R_LINE - 1), (9, R_LINE + 1), (0, M_LINE),
              (RASTER_W - 1, M_LINE), (17, RASTER_H - 1)]
    for oy in range(H - RASTER_H + 1):
        for ox in range(W - RASTER_W + 1):
            if all(at(ox + x, oy + y) == want(x, y) for x, y in probes):
                bad = sum(at(ox + x, oy + y) != want(x, y)
                          for y in range(RASTER_H) if y != R_LINE for x in range(RASTER_W))
                row = [at(ox + x, oy + R_LINE) for x in range(RASTER_W)]
                red, green = raster_color(0, RED), raster_color(0, GREEN)
                cut = next((x for x, c in enumerate(row) if c != red), RASTER_W)
                clean = all(c == red for c in row[:cut]) and all(c == green for c in row[cut:])
                lo = 2 * R_BYTE - RASTER_LAG
                ok = bad == 0 and clean and lo <= cut <= lo + RASTER_TOL
                # Bordures : (rangée, x, couleur attendue) ; présentes seulement si l'image en a.
                border = []
                if oy > 0:
                    border += [("top", at(0, 0) == red), ("top", at(W - 1, oy - 1) == red)]
                if oy + RASTER_H < H:
                    border += [("bottom", at(0, oy + RASTER_H) == green),
                               ("bottom", at(W - 1, H - 1) == green)]
                if ox > 0:
                    border += [(f"left of line {R_LINE}", at(0, oy + R_LINE) == red)]
                if ox + RASTER_W < W:
                    border += [(f"right of line {R_LINE}", at(W - 1, oy + R_LINE) == green)]
                wrong = sorted({name for name, good in border if not good})
                ok = ok and not wrong and len(border) > 0
                return ok, (f"active at ({ox},{oy}), {bad} wrong pixels outside line {R_LINE}, "
                            f"line {R_LINE} red->green at x={cut} (output pixel {lo}, "
                            f"tolerance +{RASTER_TOL}){'' if clean else ', not a single cut'}, "
                            f"borders {'ok' if not wrong else 'wrong: ' + ', '.join(wrong)}")
    return False, "active area not found"


# --- Grille ligne à ligne : HHT et VMD écrits en cours de trame -------------------------------
# Mode RGB $0022 (320 × 200, 4 plans Falcon, une ligne de 64 µs). Le programme, en superviseur
# et IPL 7, synchronisé sur le compteur vidéo comme le cas « raster », à chaque trame :
#   a. bordure haute : couleur 0 = rouge ;
#   b. fin du DE de la ligne S_HHT − 1 : HHT doublé (2 × HHT + 2 : demi-ligne deux fois plus
#      longue), puis le Timer A du MFP en mode délai (prédiviseur 64, S_TIMER comptes de
#      26,04 µs : 1 328 µs, horloge de 2,4576 MHz indépendante de la vidéo) ; à son échéance,
#      couleur 0 = vert, HHT rendu ;
#   c. fin du DE de la ligne S_VMD − 1 : VMD bit 2 (deux horloges par pixel au lieu de quatre) ;
#   d. fin de la dernière ligne : VMD rendu.
# Une ligne VMD dure la moitié d'une ligne de la trame : son effacement (de son HBB à sa fin) tombe
# dans la seconde moitié de la rangée, noir ; le reste est de la bordure.
# Jugés : (1) la première rangée dont la bordure gauche est verte. Lignes doublées dès la
# ligne S_HHT : l'échéance tombe dans la ligne S_HHT + 10 (1 318 µs / 127,7 µs), la rangée
# S_HHT + 11 est la première verte ; un HHT pris à la trame suivante la mettrait en S_HHT + 21.
# (2) Les lignes ≥ S_VMD montrent deux pixels de la ligne par pixel de l'image : les barres de
# 8 pixels de l'image écrite y font 4 pixels, et la seconde moitié de la zone active est de la
# bordure (verte). [D] Falcon_MiSTer rtl/falcon/falcon_videl.sv @ 03d7ec28 : registres
# horizontaux et largeur de pixel latchés au début de chaque ligne ; Hatari, qui rend à la VBL,
# n'est pas un juge de ce cas. [F] Aucune mesure sur un Falcon : vérité terrain du modèle.
S_HHT, S_VMD, S_TIMER = 30, 120, 51


def scan_program():
    image = image_bytes(RASTER_W, RASTER_H, 4)
    pal = b"".join(struct.pack(">I", (r << 24) | (g << 16) | b)
                   for r, g, b in (RED if i == 0 else palette_rgb(i) for i in range(16)))
    code = []
    def w16(*ws):
        code.extend(ws)
    def falcon_long(rgb):
        r, g, b = rgb
        v = (r << 24) | (g << 16) | b
        return v >> 16, v & 0xFFFF
    def wait(target, op):
        w16(0x0148, 0x0000, 0xB0BC, (target << 8) >> 16, (target << 8) & 0xFFFF, op)
    w16(0x3F3C, RASTER_MODE, 0x3F3C, 3)               # Setscreen(ecran, ecran, 3, mode)
    w16(0x2F3C, SCREEN >> 16, SCREEN & 0xFFFF, 0x2F3C, SCREEN >> 16, SCREEN & 0xFFFF)
    w16(0x3F3C, 5, 0x4E4E, 0x4FEF, 14)
    w16(0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F)       # Super(0)
    w16(0x46FC, 0x2700)                               # move.w #$2700,sr
    pal_at = len(code)
    w16(0x41FA, 0)                                    # lea palette(pc),a0
    w16(0x43F8, 0x9800, 0x303C, 15, 0x22D8, 0x51C8, 0xFFFC)    # 16 couleurs Falcon
    img_at = len(code)
    w16(0x41FA, 0)                                    # lea image(pc),a0
    w16(0x227C, SCREEN >> 16, SCREEN & 0xFFFF)
    longs = len(image) // 4
    w16(0x203C, longs >> 16, longs & 0xFFFF, 0x22D8, 0x5380, 0x66FA)
    w16(0x3C38, 0x8282, 0x3E38, 0x82C2)               # move.w HHT,d6 ; move.w VMD,d7
    w16(0x3A06, 0xDA45, 0x5445)                       # d5 = 2 × HHT + 2
    w16(0x3807, 0x0044, 0x0004)                       # d4 = VMD | 4
    w16(0x11FC, 0x0000, 0xFA19, 0x11FC, S_TIMER, 0xFA1F)   # Timer A arrêté, TADR
    w16(0x08B8, 0x0005, 0xFA13, 0x08F8, 0x0005, 0xFA07)    # IMRA masqué, IERA validé
    w16(0x23FC, 0x5649, 0x444C, MARK >> 16, MARK & 0xFFFF)   # témoin 'VIDL'
    w16(0x41F8, 0x8205)                               # lea $FFFF8205.w,a0
    top = len(code)
    wait(SCREEN, 0x66F4)                              # a.
    w16(0x21FC, *falcon_long(RED), 0x9800)
    wait(SCREEN + S_HHT * 160, 0x65F4)                # b.
    w16(0x31C5, 0x8282)                               # HHT doublé
    w16(0x11FC, 0x00DF, 0xFA0B, 0x11FC, 0x0005, 0xFA19)    # IPRA bit 5 effacé ; délai /64
    w16(0x0838, 0x0005, 0xFA0B, 0x67F8)               # attente de l'échéance
    w16(0x21FC, *falcon_long(GREEN), 0x9800)
    w16(0x11FC, 0x0000, 0xFA19, 0x11FC, S_TIMER, 0xFA1F)
    w16(0x31C6, 0x8282)                               # HHT rendu
    wait(SCREEN + S_VMD * 160, 0x65F4)                # c.
    w16(0x31C4, 0x82C2)
    wait(SCREEN + RASTER_H * 160, 0x65F4)             # d.
    w16(0x31C7, 0x82C2)
    w16(0x6000, (2 * (top - len(code) - 1)) & 0xFFFF) # bra top
    text_len = 2 * len(code)
    code[pal_at + 1] = (text_len - 2 * (pal_at + 1)) & 0xFFFF
    code[img_at + 1] = (text_len + len(pal) - 2 * (img_at + 1)) & 0xFFFF
    text = b"".join(struct.pack(">H", x & 0xFFFF) for x in code) + pal + image + bytes(4)
    head = struct.pack(">HIIIIIIH", 0x601A, len(text), 0, 0, 0, 0, 0, 0)
    return head + text + bytes(4)


def check_scan(path):
    """Rend (succès, description) : rangée de l'échéance du Timer A, barres des lignes VMD."""
    W, H, px = _read_ppm(path)
    def at(x, y):
        i = (y * W + x) * 3
        return tuple(px[i:i + 3])
    red, green = raster_color(0, RED), raster_color(0, GREEN)
    index = {raster_color(i, RED): i for i in range(1, 16)}
    index[red] = index[green] = 0
    probes = [(0, 0), (8, 0), (RASTER_W - 1, 0), (5, S_HHT - 1), (9, 3), (16, 7),
              (RASTER_W - 1, S_HHT - 1), (100, 17)]
    for oy in range(H - RASTER_H + 1):
        for ox in range(1, W - RASTER_W + 1):
            if not all(index.get(at(ox + x, oy + y), -1) == index_at(x, y, 4) for x, y in probes):
                continue
            first = next((y for y in range(RASTER_H) if at(0, oy + y) == green), None)
            lo, hi = S_HHT + 9, S_HHT + 13
            timer_ok = first is not None and lo <= first <= hi
            # Barres : longueur des plages d'un même indice, hors première et dernière.
            def runs(y, x0, x1):
                seq = [index.get(at(ox + x, oy + y), -1) for x in range(x0, x1)]
                out, n = [], 1
                for a, b in zip(seq, seq[1:]):
                    if a == b:
                        n += 1
                    else:
                        out.append(n)
                        n = 1
                return out[1:]
            before = {r for y in range(S_HHT - 8, S_HHT - 2) for r in runs(y, 0, 300)}
            after = {r for y in range(S_VMD + 2, RASTER_H - 1) for r in runs(y, 0, 140)}
            # Seconde moitié : bordure, sauf l'effacement de la ligne courte entre son HBB et sa
            # fin (HBB et HHT comptés dans l'unité de la ligne, Videl « Registres verticaux »).
            seg = [at(ox + x, oy + y) for y in range(S_VMD + 2, RASTER_H - 1) for x in range(170, RASTER_W)]
            tail = all(c in (green, (0, 0, 0)) for c in seg) and sum(c == green for c in seg) > len(seg) // 2
            ok = timer_ok and before == {8} and after == {4} and tail
            return ok, (f"active at ({ox},{oy}); first green left border at row {first} "
                        f"(expected {lo + 2}, {lo}..{hi}; {S_HHT + 21} if HHT waited for the next "
                        f"frame); bar runs before {sorted(before)}, after VMD {sorted(after)}, "
                        f"second half of VMD lines {'border' if tail else 'NOT border'}")
    return False, "active area not found"


# --- Registres verticaux en direct, fenêtre visible et largeur lue de chaque ligne ------------
# Mode RGB $0022 (320 × 200, 4 plans Falcon), couleur 0 (bordure) rouge, synchronisé sur le
# compteur vidéo comme « scan », à chaque trame :
#   a. ligne V_HBE : HBE + 8 unités (écrit après le DE de la ligne précédente, rendu après le
#      sien) : le bord gauche de la rangée est noir ;
#   b. lignes V_LWD et V_LWD + 1 : LWD 40 mots au lieu de 80, LOF 40 (le pas reste de 160
#      octets) : la seconde moitié de leur zone active est de la bordure ;
#   c. fin du DE de la ligne V_CUT − 1 : VDE = VDB + 2 × V_CUT (l'affichage s'arrête), puis le
#      Timer A en délai (V_TIMER comptes de 26,04 µs, ~10 lignes) ; à son échéance VDE rendu.
#      Les rangées de l'arrêt sont de la bordure et le compteur vidéo s'est arrêté : l'image
#      reprend avec sa rangée V_CUT ;
#   d. compteur à la rangée V_BB de l'image : VBB = VFC pair + 4 (effacement deux lignes plus
#      loin), rendu 8 rangées plus loin : des rangées entièrement noires.
# [D] Falcon_MiSTer rtl/falcon/falcon_videl.sv @ 03d7ec28 : VDB/VDE comparés au compteur au HDB
# de chaque ligne, VBB/VBE au début de la ligne, HBB/HBE/LWD latchés au début de chaque ligne,
# effacement noir. Hatari (rendu à la VBL) n'est pas un juge de ce cas. [F] Aucune mesure sur un
# Falcon : vérité terrain du modèle.
V_HBE, V_LWD, V_CUT, V_BB, V_TIMER = 20, 40, 100, 150, 25


def vscan_program():
    image = image_bytes(RASTER_W, RASTER_H, 4)
    pal = b"".join(struct.pack(">I", (r << 24) | (g << 16) | b)
                   for r, g, b in (RED if i == 0 else palette_rgb(i) for i in range(16)))
    code = []
    def w16(*ws):
        code.extend(ws)
    def wait(target, op):
        w16(0x0148, 0x0000, 0xB0BC, (target << 8) >> 16, (target << 8) & 0xFFFF, op)
    w16(0x3F3C, RASTER_MODE, 0x3F3C, 3)               # Setscreen(ecran, ecran, 3, mode)
    w16(0x2F3C, SCREEN >> 16, SCREEN & 0xFFFF, 0x2F3C, SCREEN >> 16, SCREEN & 0xFFFF)
    w16(0x3F3C, 5, 0x4E4E, 0x4FEF, 14)
    w16(0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F)       # Super(0)
    w16(0x46FC, 0x2700)                               # move.w #$2700,sr
    pal_at = len(code)
    w16(0x41FA, 0)                                    # lea palette(pc),a0
    w16(0x43F8, 0x9800, 0x303C, 15, 0x22D8, 0x51C8, 0xFFFC)    # 16 couleurs Falcon
    img_at = len(code)
    w16(0x41FA, 0)                                    # lea image(pc),a0
    w16(0x227C, SCREEN >> 16, SCREEN & 0xFFFF)
    longs = len(image) // 4
    w16(0x203C, longs >> 16, longs & 0xFFFF, 0x22D8, 0x5380, 0x66FA)
    w16(0x3238, 0x8286, 0x3438, 0x82AA, 0x3638, 0x82A4, 0x3838, 0x82A8)   # d1 HBE, d2 VDE, d3 VBB, d4 VDB
    w16(0x3A01, 0x5045)                               # d5 = HBE + 8
    w16(0x3C04, 0x0646, 2 * V_CUT)                    # d6 = VDB + 2 × V_CUT
    w16(0x11FC, 0x0000, 0xFA19, 0x11FC, V_TIMER, 0xFA1F)   # Timer A arrêté, TADR
    w16(0x08B8, 0x0005, 0xFA13, 0x08F8, 0x0005, 0xFA07)    # IMRA masqué, IERA validé
    w16(0x23FC, 0x5649, 0x444C, MARK >> 16, MARK & 0xFFFF)   # témoin 'VIDL'
    w16(0x41F8, 0x8205)                               # lea $FFFF8205.w,a0
    top = len(code)
    wait(SCREEN, 0x66F4)
    wait(SCREEN + V_HBE * 160, 0x65F4)                # a.
    w16(0x31C5, 0x8286)
    wait(SCREEN + (V_HBE + 1) * 160, 0x65F4)
    w16(0x31C1, 0x8286)
    wait(SCREEN + V_LWD * 160, 0x65F4)                # b.
    w16(0x31FC, 40, 0x8210, 0x31FC, 40, 0x820E)
    wait(SCREEN + (V_LWD + 1) * 160 + 16, 0x65F4)     # dans le DE de la seconde ligne
    w16(0x31FC, 80, 0x8210)
    wait(SCREEN + (V_LWD + 2) * 160 + 16, 0x65F4)     # LOF pris à la fin de la seconde
    w16(0x31FC, 0, 0x820E)
    wait(SCREEN + V_CUT * 160, 0x65F4)                # c.
    w16(0x31C6, 0x82AA)
    w16(0x11FC, 0x00DF, 0xFA0B, 0x11FC, 0x0005, 0xFA19)    # IPRA bit 5 effacé ; délai /64
    w16(0x0838, 0x0005, 0xFA0B, 0x67F8)               # attente de l'échéance
    w16(0x31C2, 0x82AA)                               # VDE rendu
    w16(0x11FC, 0x0000, 0xFA19, 0x11FC, V_TIMER, 0xFA1F)
    wait(SCREEN + V_BB * 160, 0x65F4)                 # d.
    w16(0x3E38, 0x82A0, 0x0247, 0xFFFE, 0x5847, 0x31C7, 0x82A4)   # VBB = (VFC & ~1) + 4
    wait(SCREEN + (V_BB + 8) * 160, 0x65F4)
    w16(0x31C3, 0x82A4)                               # VBB rendu
    w16(0x6000, (2 * (top - len(code) - 1)) & 0xFFFF) # bra top
    text_len = 2 * len(code)
    code[pal_at + 1] = (text_len - 2 * (pal_at + 1)) & 0xFFFF
    code[img_at + 1] = (text_len + len(pal) - 2 * (img_at + 1)) & 0xFFFF
    text = b"".join(struct.pack(">H", x & 0xFFFF) for x in code) + pal + image + bytes(4)
    head = struct.pack(">HIIIIIIH", 0x601A, len(text), 0, 0, 0, 0, 0, 0)
    return head + text + bytes(4)


def check_vscan(path):
    """Rend (succès, description) : HBE, LWD, VDE et VBB d'une ligne en cours de trame."""
    W, H, px = _read_ppm(path)
    def at(x, y):
        i = (y * W + x) * 3
        return tuple(px[i:i + 3])
    red, black = raster_color(0, RED), (0, 0, 0)
    index = {raster_color(i, RED): i for i in range(1, 16)}
    index[red] = 0
    probes = [(0, 0), (8, 0), (RASTER_W - 1, 0), (5, 15), (9, 3), (16, 7), (RASTER_W - 1, 15), (100, 17)]
    for oy in range(H - RASTER_H + 1):
        for ox in range(1, W - RASTER_W + 1):
            if not all(index.get(at(ox + x, oy + y), -1) == index_at(x, y, 4) for x, y in probes):
                continue
            def image_row(r, k, x0=0, x1=RASTER_W):
                return all(index.get(at(ox + x, oy + r), -1) == index_at(x, k, 4) for x in range(x0, x1, 3))
            def uniform(r, c):
                return all(at(x, oy + r) == c for x in range(W))
            hbe = at(0, oy + V_HBE) == black and at(0, oy + V_HBE - 1) == red and at(W - 1, oy + V_HBE) == red
            # HDE inchangé : la lecture continue après LWD (Videl::deWords), LOF ne compte qu'à la fin de la ligne.
            lwd = all(image_row(r, r)
                      for r in (V_LWD, V_LWD + 1)) and image_row(V_LWD + 2, V_LWD + 2)
            cut = 0
            while V_CUT + cut < RASTER_H and uniform(V_CUT + cut, red):
                cut += 1
            resumed = V_CUT + cut < RASTER_H and image_row(V_CUT + cut, V_CUT)
            blank = [r for r in range(V_CUT + cut, RASTER_H) if uniform(r, black)]
            vde = 6 <= cut <= 14 and resumed
            vbb = 4 <= len(blank) <= 10 and blank == list(range(blank[0], blank[0] + len(blank))) if blank else False
            ok = hbe and lwd and vde and vbb
            return ok, (f"active at ({ox},{oy}); HBE row {V_HBE} left edge {'black' if hbe else 'NOT black'}; "
                        f"LWD rows {V_LWD}-{V_LWD + 1} {'whole' if lwd else 'NOT whole'}; VDE cut {cut} border rows, "
                        f"{'resumed with image row %d' % V_CUT if resumed else 'NOT resumed'}; VBB "
                        f"{len(blank)} black rows{' from %d' % blank[0] if blank else ''}")
    return False, "active area not found"


def find_active(path, w, h, bpp, ste, scales):
    """Cherche la zone active (origine, échelle) ; rend (x, y, sx, sy, accord) ou None."""
    W, H, px = _read_ppm(path)
    def at(x, y):
        i = (y * W + x) * 3
        return tuple(px[i:i + 3])
    probes = [(0, 0), (w - 1, h - 1), (w // 2, h // 3), (w // 3, h - 1), (w - 1, 0), (7, 9), (17, 5)]
    for sx, sy in scales:
        if w * sx > W or h * sy > H:
            continue
        c00 = expected(0, 0, w, h, bpp, ste)
        for oy in range(H - h * sy + 1):
            for ox in range(W - w * sx + 1):
                if at(ox, oy) != c00:
                    continue
                if all(at(ox + x * sx, oy + y * sy) == expected(x, y, w, h, bpp, ste) for x, y in probes):
                    good = sum(at(ox + x * sx, oy + y * sy) == expected(x, y, w, h, bpp, ste)
                               for y in range(h) for x in range(w))
                    return ox, oy, sx, sy, good / (w * h)
    return None


def run_neost(rom, disk, monitor, frames, shot):
    cmd = [str(HEADLESS), str(rom), "--machine", "falcon", "--mem", "4m", "--monitor", monitor,
           "--disk", str(disk), "--disk-ro", "--frames", str(frames), "--screenshot", str(shot),
           "--probe", f"mark={MARK:x}:4", "--probe-every", str(frames)]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=900)
    log = r.stdout + r.stderr
    hz = next((l.split("video:")[1].strip() for l in log.splitlines() if "video:" in l), "?")
    return r.returncode == 0 and "mark=0x5649444c" in log.lower(), hz


def run_hatari(rom, disk, monitor, frames, shot_dir):
    shot = shot_dir / "hatari.png"
    work = shot_dir / "hatari"
    work.mkdir(exist_ok=True)
    (work / "shot.ini").write_text(f"screenshot {shot}\n")
    (work / "start.ini").write_text(f"b VBL = {frames} :once :trace :file {work / 'shot.ini'}\n")
    cmd = [str(HATARI), "--machine", "falcon", "--tos", str(rom), "--monitor", monitor, "--memsize", "4",
           "--dsp", "emu", "--fast-boot", "off", "--patch-tos", "on", "--disk-a", str(disk),
           "--fast-forward", "on", "--confirm-quit", "off", "--statusbar", "off", "--drive-led", "off",
           "--zoom", "1", "--aspect", "off", "--borders", "on", "--sound", "off",
           "--alert-level", "fatal", "--run-vbls", str(frames + 2), "--parse", str(work / "start.ini")]
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", HATARI_SEED="1")
    subprocess.run(cmd, capture_output=True, text=True, timeout=900, env=env, cwd=work,
                   stdin=subprocess.DEVNULL)
    if not shot.is_file():
        return None
    from PIL import Image
    ppm = shot_dir / "hatari.ppm"
    Image.open(shot).convert("RGB").save(ppm)
    return ppm


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--rom", action="append", help="ROM(s) à tester (défaut : EmuTOS 512k, TOS 4.04 si présent)")
    ap.add_argument("--quick", action="store_true", help="sous-ensemble de modes")
    ap.add_argument("--only", type=lambda s: int(s, 16), action="append", help="mode (hexadécimal)")
    ap.add_argument("--hatari", action="store_true", help="confronter aussi à l'oracle Hatari")
    ap.add_argument("--frames", type=int, default=0, help="trames émulées (défaut selon la ROM)")
    ap.add_argument("--keep", type=Path, help="garder les captures dans ce dossier")
    args = ap.parse_args()
    if not HEADLESS.is_file():
        print(f"Build required: {HEADLESS}", file=sys.stderr)
        return 2
    roms = [Path(r).resolve() for r in args.rom] if args.rom else \
        [p for p in (ROOT / "roms" / "etos512us.img", ROOT / "roms" / "tos404.img") if p.is_file()]
    if not roms:
        print("SKIP: no Falcon ROM (roms/etos512us.img)")
        return 77
    modes = [m for m in MODES if (not args.only or m[0] in args.only) and (not args.quick or m[0] in QUICK)]
    fails = 0
    total_extra = 0
    with tempfile.TemporaryDirectory(prefix="neost-videl-") as tmp:
        work = (args.keep or Path(tmp)).resolve()
        work.mkdir(parents=True, exist_ok=True)
        for rom in roms:
            frames = args.frames or (2400 if "etos" in rom.name else 4000)
            for mode, monitor, w, h, bpp, ste in modes:
                tag = f"{rom.stem}-{monitor}-{mode:04x}"
                d = work / tag
                d.mkdir(exist_ok=True)
                disk = d / "video.st"
                write_floppy(disk, {"AUTO/VIDEL.PRG": program(mode, w, h, bpp)})
                shot = d / "neost.ppm"
                ran, hz = run_neost(rom, disk, monitor, frames, shot)
                found = find_active(shot, w, h, bpp, ste, [(1, 1)]) if ran and shot.is_file() else None
                W, H, _ = _read_ppm(shot) if shot.is_file() else (0, 0, b"")
                ok = found is not None and found[4] == 1.0
                desc = (f"active {w}x{h} at ({found[0]},{found[1]}), match {100 * found[4]:.2f}%"
                        if found else "active area not found")
                # Jugés aussi : bordures horizontales et fréquence de trame.
                rate = int(hz.rsplit("@", 1)[1].split()[0]) if "@" in hz else 0
                if rate not in RATES[monitor]:
                    ok = False
                    desc += f"; {rate} Hz not in {sorted(RATES[monitor])}"
                table = BORDERS_PAL if rate == 50 else BORDERS
                if found and (monitor, mode) in table:
                    seen = (found[0], W - found[0] - w)
                    if seen != table[(monitor, mode)]:
                        ok = False
                        desc += f"; borders {seen} instead of {table[(monitor, mode)]}"
                fails += not ok
                print(f"{'PASS' if ok else 'FAIL'}: {rom.name} {monitor} mode ${mode:04X} "
                      f"({w}x{h}, {bpp} bpp) -> {W}x{H} [{hz}], {desc}")
                if args.hatari and HATARI.is_file():
                    hp = run_hatari(rom, disk, monitor, frames, d)
                    if hp is None:
                        print("   hatari: no screenshot")
                        continue
                    HW, HH, _ = _read_ppm(hp)
                    hf = find_active(hp, w, h, bpp, ste, [(1, 1), (2, 1), (1, 2), (2, 2), (4, 2), (2, 4)])
                    hdesc = (f"active at ({hf[0]},{hf[1]}) scale {hf[2]}x{hf[3]}, match {100 * hf[4]:.2f}%"
                             if hf else "active area not found")
                    print(f"   hatari: {HW}x{HH}, {hdesc}")
                if not args.keep:
                    for f in d.iterdir():
                        if f.is_file():
                            f.unlink()
        # Balayage : palette au milieu d'une ligne, mode changé entre deux lignes.
        for rom in roms if not args.only else []:
            frames = args.frames or (2400 if "etos" in rom.name else 4000)
            d = work / f"{rom.stem}-raster"
            d.mkdir(exist_ok=True)
            disk = d / "raster.st"
            write_floppy(disk, {"AUTO/RASTER.PRG": raster_program()})
            shot = d / "neost.ppm"
            ran, hz = run_neost(rom, disk, "rgb", frames, shot)
            ok, desc = check_raster(shot) if ran and shot.is_file() else (False, "program did not run")
            fails += not ok
            total_extra += 1
            print(f"{'PASS' if ok else 'FAIL'}: {rom.name} rgb mid-line palette and mode change "
                  f"between lines [{hz}], {desc}")
            if not args.keep:
                for f in d.iterdir():
                    if f.is_file():
                        f.unlink()
            # Grille ligne à ligne : HHT et VMD en cours de trame.
            d = work / f"{rom.stem}-scan"
            d.mkdir(exist_ok=True)
            disk = d / "scan.st"
            write_floppy(disk, {"AUTO/SCAN.PRG": scan_program()})
            shot = d / "neost.ppm"
            ran, hz = run_neost(rom, disk, "rgb", frames, shot)
            ok, desc = check_scan(shot) if ran and shot.is_file() else (False, "program did not run")
            fails += not ok
            total_extra += 1
            print(f"{'PASS' if ok else 'FAIL'}: {rom.name} rgb HHT and VMD written mid-frame "
                  f"[{hz}], {desc}")
            if not args.keep:
                for f in d.iterdir():
                    if f.is_file():
                        f.unlink()
            # Registres verticaux en direct, HBE et LWD d'une ligne.
            d = work / f"{rom.stem}-vscan"
            d.mkdir(exist_ok=True)
            disk = d / "vscan.st"
            write_floppy(disk, {"AUTO/VSCAN.PRG": vscan_program()})
            shot = d / "neost.ppm"
            ran, hz = run_neost(rom, disk, "rgb", frames, shot)
            ok, desc = check_vscan(shot) if ran and shot.is_file() else (False, "program did not run")
            fails += not ok
            total_extra += 1
            print(f"{'PASS' if ok else 'FAIL'}: {rom.name} rgb VDE, VBB, HBE and LWD written mid-frame "
                  f"[{hz}], {desc}")
            if not args.keep:
                for f in d.iterdir():
                    if f.is_file():
                        f.unlink()
    total = len(modes) * len(roms) + total_extra
    print(f"{'PASS' if not fails else 'FAIL'}: {total - fails}/{total} VIDEL cases")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
