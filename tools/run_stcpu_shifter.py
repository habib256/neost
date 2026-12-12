#!/usr/bin/env python3
"""Mots affichés par une ligne plein écran du STE, avec et sans scroll fin : NeoST contre fx68k + GSTMCU + Shifter.

Un programme de 68000 trace 60 lignes de 230 octets (retraits gauche et droit, stabilisateur) sur une image
ALÉATOIRE, avec $FF8265 à 0, 1, 5 ou 15. Pour quelques lignes, l'outil retrouve dans la mémoire les mots et la
colonne qui expliquent les pixels, chez le modèle puis chez NeoST, et compare. Aucune démo n'entre en jeu.

Cinq formes : classique (haute 0 → 8, stabilisateur 444-456) ; haute posée à 504 sur la ligne précédente,
stabilisateur tenu 16 cycles (440-456) ; basse rendue au cycle 12, haute posée à 0 ou à 508 ; haute tenue
16 cycles (0 → 16). La date du retour en basse résolution fait la différence, pas la durée. Les lignes sans scroll servent de
témoin : leur recopie est réglée sur de vraies démos, et le modèle y concorde.

Échelon `rtl`, grade D : shifter_video.v @ 4a6db7cc suit la logique relevée par ijor sur la puce décapsulée,
mais la date où le Shifter voit un changement de résolution y a été réglée par son auteur. [F] Colonne exacte
sur un STE : tranché par une capture.

  python3 tools/run_stcpu_shifter.py [--jobs 4]

Code 0 si tout concorde, 1 sinon, 77 sans verilator ou sans RTL.

(c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test.
"""
import argparse
import os
import random
import shutil
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import build_stcpu_bench as builder  # noqa: E402
from make_stcpu_raster import LINE, NOP, PALETTE, SCREEN, SCREEN_ROM  # noqa: E402
from make_stcpu_rom import P, ROM, movebi  # noqa: E402
from run_stcpu_raster import FIRST_LINE, PIPELINE, falling, read_ppm  # noqa: E402

HEADLESS = ROOT / "build" / "neost-headless"
FRAMES, LINES = 12, 60
_rnd = random.Random(5)
WORDS = [_rnd.getrandbits(16) for _ in range(32000)]
HI, LO, F60, F50 = 0x1684, 0x1685, 0x1885, 0x1884    # move.b d4/d5,(a3) ; move.b d5/d4,(a4)
# Écritures d'une ligne, en cycles depuis la première ; date de calage de la première écriture.
SHAPES = {
    "classique 0-8": (352, [(0, HI), (8, LO), (376, F60), (384, F50), (444, HI), (456, LO)]),
    "504-8, stab 440-456": (344, [(0, HI), (16, LO), (384, F60), (400, F50), (448, HI), (464, LO)]),
    "haute 0-12": (352, [(0, HI), (12, LO), (376, F60), (384, F50), (444, HI), (456, LO)]),
    "508-12": (348, [(0, HI), (16, LO), (380, F60), (388, F50), (448, HI), (460, LO)]),
    "haute 0-16": (352, [(0, HI), (16, LO), (376, F60), (384, F50), (444, HI), (456, LO)]),
}
SCROLLS = (0, 1, 5, 15)
SAMPLES = (4, 11, 25, 40)


def program(shape: str, scroll: int) -> bytes:
    date, writes = SHAPES[shape]
    p = P()
    p.w(0x46FC, 0x2700)
    p.w(0x4FF9).l(0x8000)
    movebi(p, 0x0A, 0xFF8001)
    movebi(p, SCREEN >> 16, 0xFF8201)
    movebi(p, (SCREEN >> 8) & 0xFF, 0xFF8203)
    movebi(p, SCREEN & 0xFF, 0xFF820D)
    movebi(p, 0, 0xFF8260)
    movebi(p, 0, 0xFF820A)
    for i, c in enumerate(PALETTE):
        p.w(0x33FC, c).l(0xFF8240 + 2 * i)
    p.w(0x21FC).addr("vbl"); p.w(0x0070)
    p.w(0x41F9).l(ROM + SCREEN_ROM)
    p.w(0x43F9).l(SCREEN)
    p.w(0x303C, 2 * len(WORDS) // 4 - 1)
    p.label("copy")
    p.w(0x22D8)
    p.fix.append((len(p.c), "copy"))
    p.w(0x51C8, 0)
    for _ in range(3):
        p.w(0x4E72, 0x2300)
    movebi(p, 2, 0xFF820A)
    for _ in range(2):
        p.w(0x4E72, 0x2300)
    p.w(0x45F9).l(0xFF8209)
    p.w(0x47F9).l(0xFF8260)
    p.w(0x49F9).l(0xFF820A)
    p.w(0x7802, 0x7A00)
    p.label("frame")
    p.w(0x4E72, 0x2300)
    p.w(0x46FC, 0x2700)
    movebi(p, 0, 0xFF8265)
    p.label("sync")                            # calage sans gigue, cf. make_stcpu_raster.py
    p.w(0x1012)
    p.b8(0x6700, "sync")
    p.w(0x7420, 0x9400, 0xE56E)
    p.w(*([NOP] * (8 * LINE // 4)))
    movebi(p, scroll, 0xFF8265)
    p.w(*([NOP] * ((2 * LINE - 20 + date) // 4)))
    for _ in range(LINES):
        for k, (at, op) in enumerate(writes):
            following = writes[k + 1][0] if k + 1 < len(writes) else LINE
            p.w(op)
            p.w(*([NOP] * ((following - at - 8) // 4)))
    movebi(p, 0, 0xFF8265)
    p.w(0x4EF9).addr("frame")
    p.label("vbl")
    p.w(0x4E73)
    image = bytearray(p.done_dbra())
    assert len(p.c) < SCREEN_ROM
    image += bytes(max(0, SCREEN_ROM + 2 * len(WORDS) - len(image)))
    image[SCREEN_ROM:SCREEN_ROM + 2 * len(WORDS)] = struct.pack(f">{len(WORDS)}H", *WORDS)
    return bytes(image)


def _ste4(n: int) -> int:                      # ordre des bits 0321 de la palette STE
    return ((n & 7) << 1) | (n >> 3)


COLOURS = {tuple(_ste4((c >> s) & 15) * 17 for s in (8, 4, 0)): i for i, c in enumerate(PALETTE)}


def capture(job) -> dict:
    """{ligne: (index de couleur du modèle, de NeoST)} ; None hors écran."""
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / "r.img").write_bytes(program(*job))
        subprocess.run([str(builder.BINARY), str(tmp / "r.img"), str(FRAMES), "20000", "16", str(tmp / "x.bin")],
                       check=True, capture_output=True, timeout=900, cwd=builder.BUILD,
                       env=dict(os.environ, NEOST_STCPU_VIDEO=str(tmp / "v.bin")))
        subprocess.run([str(HEADLESS), str(tmp / "r.img"), "--machine", "ste", "--mem", "4m", "--frames", str(FRAMES),
                        "--no-disk", "--screenshot", str(tmp / "n.ppm")],
                       check=True, capture_output=True, timeout=300, cwd=ROOT)
        raw = (tmp / "v.bin").read_bytes()
        w, h, pix = read_ppm(tmp / "n.ppm")
    words = struct.unpack(f"<{len(raw) // 2}H", raw)
    starts = falling(words, 13)
    pix, h = pix[9 * w * 3:], h - 9             # 9 lignes de fond de la capture PAL étendue
    out = {}
    for y in range(h):
        li = FIRST_LINE + y - 29
        if not 0 <= li < len(starts) - 1:
            continue
        line, model = words[starts[li]:starts[li + 1]], []
        for x in range(w):
            t = PIPELINE + (x - 48) * 4 + 1
            lit = 0 <= t < len(line) and (line[t] >> 12) & 1
            model.append(COLOURS.get(tuple(((line[t] >> s) & 15) * 17 for s in (8, 4, 0))) if lit else None)
        out[y] = (model, [COLOURS.get(tuple(pix[(y * w + x) * 3:(y * w + x) * 3 + 3])) for x in range(w)])
    return out


_decoded: dict = {}


def decoded(start: int) -> list:
    if start not in _decoded:
        out = []
        for g in range(30):
            q = WORDS[start + 4 * g:start + 4 * g + 4]
            q = q if len(q) == 4 else [0] * 4
            out += [sum(((q[p] >> b) & 1) << p for p in range(4)) for b in range(15, -1, -1)]
        _decoded[start] = out
    return _decoded[start]


def locate(row, low: int, high: int) -> tuple[int, int, int]:
    """(pixels justes sur 280, octet de départ, décalage) du meilleur décodage de la mémoire."""
    best = (0, 0, 0)
    for start in range(max(0, low), high):
        d = decoded(start)
        for s in range(-16, 17):
            if sum(row[200 + k] == d[200 + k + s] for k in range(20)) >= 17:
                best = max(best, (sum(row[x] == d[x + s] for x in range(60, 340)), 2 * start, s))
    return best


def verdict(job) -> tuple[str, bool]:
    shape, scroll = job
    rows = capture(job)
    opened = [y for y, (_, n) in rows.items() if sum(c not in (None, 0) for c in n[16:44]) > 15]
    name = f"{shape:<20} scroll {scroll:2d}"
    if len(opened) < LINES - 5:
        return f"{name} : bordure non ouverte ({len(opened)} lignes)", False
    first = opened[0]
    base = locate(rows[first - 1][1], 0, 2000)[1] + 160
    stride = 232 if scroll else 230
    notes = []
    for k in SAMPLES:
        guess = (base + k * stride) // 2
        model, neost = (locate(rows[first + k][i], guess - 24, guess + 25) for i in (0, 1))
        if min(model[0], neost[0]) < 270:
            notes.append(f"ligne {k} illisible ({model[0]}, {neost[0]} px sur 280)")
        elif model[1:] != neost[1:]:
            notes.append(f"ligne {k} : {model[1] - neost[1]:+d} octets, {model[2] - neost[2]:+d} px")
    return f"{name} : {'; '.join(notes) or 'mots et colonnes identiques'}", not notes


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--jobs", type=int, default=4)
    a = ap.parse_args()
    if not shutil.which("verilator"):
        print("SKIP — Shifter du STE : verilator absent")
        return 77
    if not (builder.FX / "fx68k.sv").exists() or not (builder.G / "tb" / "ste_tb.v").exists():
        print("SKIP — Shifter du STE : RTL absents (tools/setup_silicon_refs.sh)")
        return 77
    if not builder.BINARY.exists():
        builder.build()
    bad = 0
    with ThreadPoolExecutor(a.jobs) as pool:
        for text, ok in pool.map(verdict, [(s, c) for s in SHAPES for c in SCROLLS]):
            bad += not ok
            print(f"  {'OK   ' if ok else 'ÉCART'} {text}", flush=True)
    print(f"{'PASS' if not bad else 'FAIL'} — Shifter du STE, plein écran avec scroll fin, {bad} écart(s)")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
