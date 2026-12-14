#!/usr/bin/env python3
"""Amorce EmuTOS avec un pilote Joebar Nova original depuis une disquette temporaire."""

import argparse
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

from compare_screenshot import _read_ppm
from run_libretro import write_floppy

ROOT = Path(__file__).resolve().parents[1]
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
CASES = {
    "tt": ("etos512us.img", "T0",
           "ce37b9458f45658637372a7e0d1c8ea9082bb5dee2841069398e9af1dafc9501", ["--tt-ram", "4m"]),
    "megaste": ("etos256fr.img", "ET4000.T0",
                "e2295268283802f34401e010f42b61b84dc7a4a0e18851b7fcb856465498565c", []),
}
HICOLOR = {
    ("tt", "T4"): ("T4", "86fe30d3145f87d9105522ac2b8ad399012adb01ead28434715b32df3ca2d390"),
    ("megaste", "T4"): ("ET4000.T4", "ebf5eab2b1ab90f1549edb5fd1e796fd399d9ab57dc871f83583e359393ac454"),
    ("megaste", "T8"): ("ET4000.T8", "2b3b611f6cb76dbfd280a76fac27d134d4c18160285c05039adeaf824246cbad"),
}
HICOLOR_MODES = {
    ("tt", "rgb555"): ("T4", 5),
    ("tt", "rgb565"): ("T4", 4),
    ("megaste", "rgb555"): ("T4", 4),
    ("megaste", "rgb565"): ("T8", 4),
}
# L'ordre des entrées PRG dans AUTO fixe l'ordre d'amorçage sous TOS.
AUTO = ("EMULATOR.PRG", "MENU.PRG", "STA_VDI.PRG", "EMULATOR.BIB", "MENU.INF", "STA_VDI.BIB")


def run(machine, archive, headless, directory, mode):
    rom, member_root, expected_hash, options = CASES[machine]
    hicolor = mode != "standard"
    package = "T0"
    if hicolor:
        package, mode_index = HICOLOR_MODES[machine, mode]
        member_root, expected_hash = HICOLOR[machine, package]
    if hashlib.sha256(archive.read_bytes()).hexdigest() != expected_hash:
        raise ValueError(f"{archive}: expected the original Joebar {package} distribution")

    disk = directory / "nova.st"
    with zipfile.ZipFile(archive) as driver:
        files = {f"AUTO/{name}": driver.read(f"{member_root}/AUTO/{name}") for name in AUTO}
    checks = []
    if hicolor:
        # Le premier mot de MENU.INF sélectionne une entrée 1..n de STA_VDI.BIB.
        # Seule la configuration de la disquette temporaire change.
        menu = "AUTO/MENU.INF"
        files[menu] = mode_index.to_bytes(2, "big") + files[menu][2:]
        # (x=32, y=200), huit pixels du damier vert/blanc en mémoire vidéo.
        checks = ["--dump-at", "1999", "fec3e840", "16", str(directory / "vram.bin")]
    write_floppy(disk, files)
    capture = directory / f"{machine}.ppm"
    result = subprocess.run(
        [str(headless.resolve()), str(ROOT / "roms" / rom), "--machine", machine, "--mem", "4m",
         "--nova", *options, "--disk", str(disk), "--disk-ro", "--frames", "2000",
         "--walk-mouse", "--screenshot", str(capture), *checks],
        cwd=ROOT, capture_output=True, text=True, timeout=180,
    )
    if result.returncode:
        raise ValueError(result.stderr)
    width, height, rgb = _read_ppm(capture)
    expected_size = (640, 480) if hicolor else (1024, 768)
    if (width, height) != expected_size:
        raise ValueError(f"{machine}: expected Nova {expected_size}, got {width}x{height}\n{result.stderr}")
    if hicolor:
        expected = bytes.fromhex("e007ffff" if mode == "rgb565" else "e003ffff") * 4
        if (directory / "vram.bin").read_bytes() != expected:
            raise ValueError(f"{machine}: {mode} pixel encoding differs in VRAM")
        start = (200 * width + 32) * 3
        if rgb[start:start + 24] != bytes.fromhex("00ff00ffffff") * 4:
            raise ValueError(f"{machine}: {mode} green and white desktop pixels differ")

    menu = rgb[:width * 18 * 3]
    background = rgb[(height // 3) * width * 3:(2 * height // 3) * width * 3]
    green = sum(g > r and g > b for r, g, b in zip(background[0::3], background[1::3], background[2::3]))
    black_menu = sum(r == g == b == 0 for r, g, b in zip(menu[0::3], menu[1::3], menu[2::3]))
    if green < width * height // 12 or black_menu < 100:
        raise ValueError(f"{machine}: no color GEM desktop (green={green}, menu text pixels={black_menu})")
    print(f"PASS: {machine} Joebar Nova {package} {mode} "
          f"color GEM desktop {width}x{height}")
    return capture.read_bytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("machine", choices=CASES)
    parser.add_argument("archive", type=Path, help="original Joebar Nova ZIP for the selected machine and mode")
    parser.add_argument("--mode", choices=("standard", "rgb555", "rgb565"), default="standard",
                        help="standard uses T0, HiColor uses T4 or T8 per machine")
    parser.add_argument("--headless", type=Path, default=HEADLESS)
    parser.add_argument("--screenshot", type=Path, help="copy the verified PPM to this path")
    args = parser.parse_args()
    try:
        with tempfile.TemporaryDirectory(prefix="neost-nova-") as directory:
            image = run(args.machine, args.archive, args.headless, Path(directory), args.mode)
        if args.screenshot:
            args.screenshot.write_bytes(image)
    except (OSError, ValueError, zipfile.BadZipFile, KeyError, subprocess.SubprocessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
