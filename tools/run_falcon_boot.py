#!/usr/bin/env python3
"""Vérifie que le TOS Falcon demandé démarre avec la mémoire demandée et ouvre le menu Desk."""
import argparse
import hashlib
import subprocess
import sys
import tempfile
from pathlib import Path

from compare_screenshot import _read_ppm
from run_libretro import write_floppy, write_prg

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
RAM = {"402": "1m", "404": "4m"}

# « Desk  File  View  Options », rectangle de 240 × 8 pixels en haut à gauche.
# [D] Captures Hatari 36a8acf0, Falcon/VGA sans disque, VBL 6500, TOS 4.02
# et 4.04. Dans les PNG 726 × 400, prendre (86 + 2x, 2y) en zone active.
# Un octet par pixel d'encre (1)
# ou de fond (0) pour isoler le verdict du bureau du réglage des couleurs.
MENU_SHA256 = "3798b92b6c23f3586a375693f7138dbadb9a56976bc3cfea7da4513312595fce"

# Texte « Desktop Info... » après mouvement IKBD. Empreinte de non-régression
# du menu ouvert sur les deux ROM, hors du pointeur ; capture décrite dans FALCON_BRINGUP.
DESK_INFO_SHA256 = "baca404954494a15f04d6269ac4bec2d07b64f4d67430e531bdfa74c099e6ce7"


def ink_hash(shot, x, y, width, height):
    w, h, pixels = _read_ppm(shot)
    # Bureau ST basse sur VGA : 320 × 200 actifs, bordures de 8 pixels du VIDEL
    # (fenêtre HBE…HBB de TOS 4.04, cf. core/Videl.cpp). Seule la zone active est hachée.
    if (w, h) != (336, 200):
        raise ValueError(f"expected 336x200 (320x200 + VIDEL borders), got {w}x{h}")
    x += 8
    ink = bytearray()
    for row in range(y, y + height):
        first = (row * w + x) * 3
        for i in range(first, first + width * 3, 3):
            ink.append(pixels[i:i + 3] == bytes(3))
    return hashlib.sha256(ink).hexdigest()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("version", choices=RAM)
    parser.add_argument("--mem", choices=("1m", "4m", "14m"))
    parser.add_argument("--hd", action="store_true",
                        help="boot the AUTO probe from a 1.44 MB high-density floppy")
    args = parser.parse_args()
    mem = args.mem or RAM[args.version]
    rom = ROOT / "roms" / f"tos{args.version}.img"
    if not rom.is_file():
        print(f"SKIP: optional Atari ROM missing ({rom.name})")
        return 77
    if not HEADLESS.is_file():
        print(f"Build required: {HEADLESS}", file=sys.stderr)
        return 2
    with tempfile.TemporaryDirectory(prefix="neost-falcon-") as work:
        d = Path(work)
        moves = "U" * 70 + "L" * 90 + "." * 8 + "R" * 4
        media = ["--no-disk"]
        marker = 0x800900 if mem == "14m" else 0x200000
        if mem == "14m" or args.hd:
            # Le TOS doit charger le PRG depuis A:\AUTO ; avec 14 Mio il écrit au-delà
            # de 4 Mio. MOVE.L #'FALC',marker puis GEMDOS Pterm0. --hd : disquette HD
            # 1,44 Mo, que l'AJAX ne lit que si TOS a réglé $FF860E sur la haute densité.
            prg = d / "CHECK.PRG"
            disk = d / "probe.st"
            write_prg(prg, [0x23FC, 0x4641, 0x4C43, marker >> 16, marker & 0xFFFF, 0x4267, 0x4E41])
            write_floppy(disk, {"AUTO/CHECK.PRG": prg.read_bytes()}, high_density=args.hd)
            media = ["--disk", str(disk), "--disk-ro", "--probe", f"auto_marker={marker:x}:4",
                     "--probe-every", "3000"]
        run = subprocess.run([str(HEADLESS), str(rom), "--machine", "falcon",
                              "--mem", mem, *media, "--frames", "3250",
                              "--dump-at", "2999", "42e", "4", str(d / "phystop"),
                              "--shot-every", "3000", str(d / "desktop"),
                              "--mouse-at", "3001", moves, "--screenshot", str(d / "desk.ppm")],
                             capture_output=True, text=True, timeout=300)
        if run.returncode or "CPU halted" in run.stderr:
            print(run.stderr, file=sys.stderr)
            return 1
        try:
            phystop = int.from_bytes((d / "phystop").read_bytes(), "big")
            if phystop != (int(mem[:-1]) << 20):
                raise ValueError(f"TOS phystop is ${phystop:08x} for {mem} RAM")
            if (mem == "14m" or args.hd) and "auto_marker=0x46414c43" not in (run.stdout + run.stderr).lower():
                raise ValueError("floppy AUTO program did not write the expected marker")
            if ink_hash(d / "desktop03000.ppm", 0, 0, 240, 8) != MENU_SHA256:
                raise ValueError("desktop menu pixels differ at frame 3000")
            if ink_hash(d / "desk.ppm", 40, 11, 120, 8) != DESK_INFO_SHA256:
                raise ValueError("Desk menu did not open after mouse movement")
        except (OSError, ValueError) as exc:
            print(f"FAIL: {exc}", file=sys.stderr)
            return 1
    hd = ", AUTO program read from a 1.44 MB floppy" if args.hd else ""
    print(f"PASS: {rom.name}, {mem} RAM identified by TOS, GEM desktop and Desk menu{hd}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
