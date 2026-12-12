#!/usr/bin/env python3
"""Lignes truquées du STE, entières et au pixel : NeoST contre fx68k + GSTMCU + Shifter.

Un programme de 68000 pose ses écritures de résolution, de fréquence et de scroll sur 40 lignes, devant une image
ALÉATOIRE. Toute la trame se compare, colonne par colonne, lignes ordinaires d'avant et d'après comprises : le Shifter
garde son état, une ligne truquée décale donc celles qui suivent, et parfois la trame suivante. En moyenne
résolution, une colonne vaut la moyenne de ses deux demi-pixels. Aucune démo n'entre en jeu.

Une forme qui alterne d'une trame à l'autre passe si l'une des deux trames voisines de NeoST concorde : rien ne dit
laquelle correspond à la douzième du modèle. Colonnes 408 et suivantes exclues sur une ligne stabilisée : NeoST y
suit un relevé OSSC d'un vrai STE [A], que le modèle contredit d'un pixel.

Hors champ, parce que la Glue de NeoST s'y écarte (longueur de ligne, pas le Shifter) : haute résolution tenue plus
de 24 cycles. [F] Moyenne résolution posée dès le début d'une ligne ordinaire : plusieurs régimes stables, le
résultat dépend de tout ce qui précède.

Échelon `rtl`, grade D (bloc « moyen »). Contre-épreuves sur vrai STE : docs/CLOSURE_CHANTIER.md § Cycle 9 et
l'étalon vibecoding_ste.

  python3 tools/run_stcpu_lines.py [--jobs 4] [--only NOM]

Code 0 si tout concorde, 1 sinon, 77 sans verilator ou sans RTL.

(c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test.
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from make_stcpu_raster import LINE, NOP, PALETTE, SCREEN, SCREEN_ROM  # noqa: E402
from make_stcpu_rom import P, ROM, movebi  # noqa: E402
from run_stcpu_raster import FIRST_LINE, PIPELINE, falling, read_ppm  # noqa: E402
from run_stcpu_shifter import HEADLESS, WORDS, builder  # noqa: E402

LINES, FRAMES = 40, 12
# (a3) = $FF8260, (a4) = $FF820A, (a1) = $FF8265 ; d4 = 2, d5 = 0, d3 = 1, d7 = scroll.
HI, LO, MED, F60, F50, SC0 = 0x1684, 0x1685, 0x1683, 0x1885, 0x1884, 0x1285
STAB = [(444, HI), (456, LO)]
RIGHT = [(376, F60), (384, F50)]


def rez(n: int, low: bool) -> list:
    """Séquence de DHS Double Rez Trouble : haute de 504 à 4, puis basse ou moyenne, bordure droite ouverte."""
    if n == 0:
        return RIGHT + [(504, HI)]
    if n == LINES - 1:
        return [(4, LO)]
    return [(4, LO if low else MED)] + RIGHT + [(504, HI)]


SHAPES = {
    "classique": ([(0, HI), (8, LO)] + RIGHT + STAB, (0, 1, 5, 15)),
    "basse au cycle 12": ([(0, HI), (12, LO)] + RIGHT + STAB, (0, 1, 5, 15)),
    "haute 0-16": ([(0, HI), (16, LO)] + RIGHT + STAB, (0, 5)),
    "droite seule": (RIGHT, (0, 5)),
    "sans stabilisateur": ([(0, HI), (8, LO)] + RIGHT, (0, 5)),
    "gauche seule": ([(0, HI), (8, LO)], (0, 5)),
    "haute 0-16 sans stab": ([(0, HI), (16, LO), (376, F60), (392, F50)], (0, 5)),
    "basse puis moyenne 200": ([(8, LO), (200, MED)], (0, 5)),
    "basse puis moyenne 204": ([(8, LO), (204, MED)], (0, 5)),
    "basse puis moyenne 208": ([(8, LO), (208, MED)], (0, 5)),
    "moyenne 84-96": (lambda n: [(84, MED), (96, LO)] if n == 3 else [], (0,)),
    "moyenne 84-104": (lambda n: [(84, MED), (104, LO)] if n == 3 else [], (0,)),
    "moyenne 148-160": (lambda n: [(148, MED), (160, LO)] if n == 3 else [], (0,)),
    "VibeCoding": ([(0, HI), (12, LO), (232, SC0), (248, MED)] + RIGHT + [(480, LO)], (5,)),
    "Double Rez basse": (lambda n: rez(n, True), (0, 5)),
    "Double Rez moyenne": (lambda n: rez(n, False), (0,)),
    "Double Rez mixte": (lambda n: rez(n, n < 20), (0,)),
}


def program(shape: str, scroll: int) -> bytes:
    spec = SHAPES[shape][0]
    lines = spec if callable(spec) else (lambda n: spec)
    p = P()
    p.w(0x46FC, 0x2700)
    p.w(0x4FF9).l(0x8000)
    for v, a in ((0x0A, 0xFF8001), (SCREEN >> 16, 0xFF8201), ((SCREEN >> 8) & 0xFF, 0xFF8203),
                 (SCREEN & 0xFF, 0xFF820D), (0, 0xFF8260), (0, 0xFF820A), (0, 0xFF820F)):
        movebi(p, v, a)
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
    p.w(0x43F9).l(0xFF8265)
    p.w(0x7802, 0x7A00, 0x7601, 0x7E00 | scroll)
    p.label("frame")
    p.w(0x4E72, 0x2300)
    p.w(0x46FC, 0x2700)
    movebi(p, 0, 0xFF8265)
    movebi(p, 0, 0xFF820F)
    p.w(NOP, NOP, NOP, NOP)
    p.label("sync")                            # calage sans gigue, cf. make_stcpu_raster.py
    p.w(0x1012)
    p.b8(0x6700, "sync")
    p.w(0x7420, 0x9400, 0xE56E)
    p.w(*([NOP] * (8 * LINE // 4)))
    movebi(p, scroll, 0xFF8265)
    p.w(*([NOP] * ((2 * LINE - 20 + 352) // 4)))
    now = 0
    for at, op in sorted((n * LINE + c, o) for n in range(LINES) for c, o in lines(n)):
        assert at >= now
        p.w(*([NOP] * ((at - now) // 4)))
        p.w(op)
        now = at + 8
    p.w(*([NOP] * ((LINES * LINE - now) // 4)))
    movebi(p, 0, 0xFF8265)
    movebi(p, 0, 0xFF8260)
    p.w(0x4EF9).addr("frame")
    p.label("vbl")
    p.w(0x4E73)
    image = bytearray(p.done_dbra())
    assert len(p.c) < SCREEN_ROM
    image += bytes(max(0, SCREEN_ROM + 2 * len(WORDS) - len(image)))
    image[SCREEN_ROM:SCREEN_ROM + 2 * len(WORDS)] = struct.pack(f">{len(WORDS)}H", *WORDS)
    return bytes(image)


def verdict(job) -> tuple[str, bool]:
    shape, scroll = job
    spec = SHAPES[shape][0]
    last = 408 if not callable(spec) and STAB[0] in spec else 416
    name = f"{shape:<23} scroll {scroll:2d}"
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        (tmp / "r.img").write_bytes(program(shape, scroll))
        subprocess.run([str(builder.BINARY), str(tmp / "r.img"), str(FRAMES), "20000", "16", str(tmp / "x.bin")],
                       check=True, capture_output=True, timeout=900, cwd=builder.BUILD,
                       env=dict(os.environ, NEOST_STCPU_VIDEO=str(tmp / "v.bin")))
        raw = (tmp / "v.bin").read_bytes()
        shots = []
        for frames in (FRAMES, FRAMES + 1):
            subprocess.run([str(HEADLESS), str(tmp / "r.img"), "--machine", "ste", "--mem", "4m", "--frames", str(frames),
                            "--no-disk", "--screenshot", str(tmp / "n.ppm")],
                           check=True, capture_output=True, timeout=300, cwd=ROOT)
            shots.append(read_ppm(tmp / "n.ppm"))
    words = struct.unpack(f"<{len(raw) // 2}H", raw)
    starts = falling(words, 13)
    wrong, lit = [0, 0], 0
    for y in range(shots[0][1] - 9):            # 9 lignes de fond de la capture PAL étendue
        li = FIRST_LINE + y - 29
        if not 0 <= li < len(starts) - 1:
            continue
        for x in range(last):
            t = starts[li] + PIPELINE + (x - 48) * 4 + 1
            a, b = words[t], words[t + 2] if t + 2 < len(words) else 0
            if not (a >> 12 & 1 and b >> 12 & 1):
                continue
            want = [(((a >> s) & 15) * 17 + ((b >> s) & 15) * 17) // 2 for s in (8, 4, 0)]
            lit += any(want)
            for k, (w, _, pix) in enumerate(shots):
                at = ((y + 9) * w + x) * 3
                wrong[k] += any(abs(pix[at + c] - want[c]) > 1 for c in range(3))
    if lit < 40000:
        return f"{name} : image absente", False
    return f"{name} : " + ("image identique" if min(wrong) == 0 else f"{min(wrong)} px faux"), min(wrong) == 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--only", help="une seule forme")
    a = ap.parse_args()
    if not shutil.which("verilator"):
        print("SKIP — lignes truquées du STE : verilator absent")
        return 77
    if not (builder.FX / "fx68k.sv").exists() or not (builder.G / "tb" / "ste_tb.v").exists():
        print("SKIP — lignes truquées du STE : RTL absents (tools/setup_silicon_refs.sh)")
        return 77
    if not builder.BINARY.exists():
        builder.build()
    jobs = [(s, c) for s, (_, scrolls) in SHAPES.items() if a.only in (None, s) for c in scrolls]
    bad = 0
    with ThreadPoolExecutor(a.jobs) as pool:
        for text, ok in pool.map(verdict, jobs):
            bad += not ok
            print(f"  {'OK   ' if ok else 'ÉCART'} {text}", flush=True)
    print(f"{'PASS' if not bad else 'FAIL'} — lignes truquées du STE, {len(jobs)} cas, {bad} écart(s)")
    return 1 if bad or not jobs else 0


if __name__ == "__main__":
    sys.exit(main())
