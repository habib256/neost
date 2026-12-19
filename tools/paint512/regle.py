#!/usr/bin/env python3
"""Vérifier l'afficheur AUTO sur ST (WS1 à WS4) et STE dans NeoST.

Le motif rouge/vert/bleu de neostgames/demos/neostmegademo/regle.py est étendu aux 16 index,
avec des teintes qui changent par ligne et des pixels entrelacés en bas.
Un SPU fourni en argument remplace le motif. Les ROM restent des entrées
locales du test. La disquette, la référence et les captures PPM sont conservées.
"""

import argparse
import os
import re
import shlex
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
WIDTH, HEIGHT = 320, 199
BITMAP_BYTES = 32000
LAST_FRAMES = 5


def slot(x, c):
    x1 = 10 * c + (-5 if c & 1 else 1)
    return c + 16 * (int(x >= x1) + int(x >= x1 + 160))


def probe():
    # Chaque rangée unie vérifie toutes les abscisses d'un index.
    # Le motif spatial du bas vérifie aussi l'ordre des plans.
    bitmap = bytearray(160)
    palette = bytearray()
    for y in range(HEIGHT):
        indexes = [y % 16 if y < 160 else (x ^ (x >> 4) ^ y) % 16 for x in range(WIDTH)]
        for start in range(0, WIDTH, 16):
            for plane in range(4):
                bits = sum(((c >> plane) & 1) << (15 - p)
                           for p, c in enumerate(indexes[start:start + 16]))
                bitmap += struct.pack(">H", bits)
        for channel in range(3):
            for c in range(16):
                levels = [(c + y) % 3, (c + y // 3) % 3, (c + y // 9) % 3]
                levels[channel] = 3 + (c + y) % 5
                palette += struct.pack(">H", levels[0] << 8 | levels[1] << 4 | levels[2])
    return bytes(bitmap + palette)


def render(spu, ste=False):
    """Oracle SPU indépendant de l'assembleur et de SpectrumDisk.cpp."""
    bitmap = struct.unpack_from(">16000H", spu)
    palette = struct.unpack_from(">9552H", spu, BITMAP_BYTES)
    rgb = bytearray()
    for y in range(HEIGHT):
        for x in range(WIDTH):
            base = (y + 1) * 80 + x // 16 * 4
            bit = 15 - x % 16
            c = sum(((bitmap[base + p] >> bit) & 1) << p for p in range(4))
            word = palette[y * 48 + slot(x, c)]
            # Le bit 3 du STE vaut une demi-marche.
            for shift in (8, 4, 0):
                nibble = word >> shift
                rgb.append((nibble & 7) * 34 + (17 if ste and nibble & 8 else 0))
    return rgb


def compare(path, expected):
    header = re.match(rb"P6\s+(\d+)\s+(\d+)\s+255\n", data := path.read_bytes())
    if not header:
        raise ValueError(f"{path}: invalid PPM header")
    w, h = map(int, header.groups())
    pixels = data[header.end():]
    if len(pixels) != w * h * 3 or w != 416 or h not in (276, 285):
        raise ValueError(f"{path}: unexpected framebuffer size {w}x{h}")
    # Coordonnées de la zone utile PAL reprises de tools/run_spec512_truth.py.
    left, top = 48, 30 + h - 276
    first = None
    bad = 0
    for y in range(HEIGHT):
        a = ((y + top) * w + left) * 3
        b = y * WIDTH * 3
        for x in range(WIDTH):
            if pixels[a:a + 3] != expected[b:b + 3]:
                if first is None:
                    first = (x, y, tuple(pixels[a:a + 3]), tuple(expected[b:b + 3]))
                bad += 1
            a += 3
            b += 3
    return bad, first


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True, help="Directory for disk and captures")
    parser.add_argument("--spu", type=Path, help="Use this SPU instead of the test pattern")
    parser.add_argument("--st-rom", type=Path, default=ROOT / "roms/etos192uk.img")
    parser.add_argument("--ste-rom", type=Path, default=ROOT / "roms/etos256uk.img")
    parser.add_argument("--frames", type=int, default=1200)
    args = parser.parse_args()
    headless = ROOT / "build/neost-headless"
    for path in (headless, args.st_rom, args.ste_rom):
        if not path.is_file():
            parser.error(f"Missing test input: {path}")
    if args.frames < LAST_FRAMES:
        parser.error(f"--frames must be at least {LAST_FRAMES}")

    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    spu = args.spu.resolve() if args.spu else out / "probe.spu"
    if args.spu is None:
        spu.write_bytes(probe())
    source = spu.read_bytes()
    if len(source) != 51104:
        parser.error(f"Invalid SPU file size: {spu}")
    expected = render(source)
    (out / "expected.ppm").write_bytes(f"P6\n{WIDTH} {HEIGHT}\n255\n".encode() + expected)

    disk = out / "spectrum.st"
    with tempfile.TemporaryDirectory() as tmp:
        cli = Path(tmp) / "make_disk"
        util = ROOT / "src/util"
        subprocess.run(
            [*shlex.split(os.environ.get("CXX", "c++")), "-std=c++17", "-O2",
             "-Wall", "-Wextra", "-Werror", "-I", str(util.parent), str(HERE / "make_disk.cpp"),
             str(util / "SpectrumDisk.cpp"), str(util / "Spectrum512.cpp"), "-o", str(cli)],
            check=True,
        )
        subprocess.run([str(cli), str(spu), str(disk)], check=True)

    ok = True
    cases = [("st", args.st_rom, ws) for ws in range(1, 5)] + [("ste", args.ste_rom, None)]
    start = args.frames - LAST_FRAMES + 1
    for machine, rom, ws in cases:
        tag = f"st-ws{ws}" if ws else "ste"
        if not ws:
            expected = render(source, ste=True)
            (out / "expected-ste.ppm").write_bytes(f"P6\n{WIDTH} {HEIGHT}\n255\n".encode() + expected)
        prefix = out / f"{tag}-"
        cmd = [str(headless), str(rom.resolve()), "--machine", machine, "--mem", "1m",
               "--disk", str(disk), "--disk-ro", "--frames", str(args.frames),
               "--shot-from", str(start), "--shot-every", "1", str(prefix)]
        if ws:
            cmd += ["--wakestate", str(ws)]
        logpath = out / f"{tag}.log"
        with logpath.open("w") as log:
            subprocess.run(cmd, stdout=log, stderr=subprocess.STDOUT, check=True, timeout=180, cwd=ROOT)
        log = logpath.read_text()
        if (f"machine: {machine} |" not in log or
                not re.search(r"video: 416x(?:276|285) @ 50 Hz", log)):
            raise ValueError(f"{tag}: expected {machine.upper()} at 50 Hz, see {logpath}")
        worst = 0
        for frame in range(start, args.frames + 1):
            path = Path(f"{prefix}{frame:05}.ppm")
            bad, first = compare(path, expected)
            worst = max(worst, bad)
            if bad:
                print(f"{path.name}: {bad} different pixels, first (x, y, actual, expected) {first}")
        print(f"{tag}: {worst}/{WIDTH * HEIGHT} different pixels at most over {LAST_FRAMES} captures",
              flush=True)
        ok &= worst == 0
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
