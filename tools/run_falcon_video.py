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
BORDERS = {("vga", 0x001A): (0, 0), ("vga", 0x0119): (16, 16), ("vga", 0x0192): (8, 8),
           ("rgb", 0x0022): (40, 58), ("rgb", 0x002A): (80, 120), ("rgb", 0x0064): (8, 26),
           ("rgb", 0x006B): (16, 56), ("rgb", 0x00A2): (28, 72), ("rgb", 0x0028): (82, 118),
           ("tv", 0x0022): (40, 58)}
# 59 : NTSC à 59,94 Hz arrondi par défaut dans « @ NN Hz » selon le mode.
# Tables PAL de TOS 4.04 (RGB et TV à 50 Hz, NVRAM d'usine PAL) : HBB de la seconde
# demi-ligne différent, bordure droite plus large de 1 à 2 pixels (relevé du 2026-12-04).
BORDERS_PAL = {("rgb", 0x0022): (40, 60), ("rgb", 0x002A): (80, 121), ("rgb", 0x0064): (8, 28),
               ("rgb", 0x006B): (16, 57), ("rgb", 0x00A2): (28, 72), ("rgb", 0x0028): (82, 119),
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
    print(f"{'PASS' if not fails else 'FAIL'}: {len(modes) * len(roms) - fails}/{len(modes) * len(roms)} VIDEL modes")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
