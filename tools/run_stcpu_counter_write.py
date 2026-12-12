#!/usr/bin/env python3
"""Compteur vidéo du STE réécrit pendant que la ligne s'affiche : NeoST contre fx68k + GSTMCU + Shifter.

Un programme de 68000 écrit LINEWID et $FF8205/07/09 sur UNE ligne, à une date choisie, devant une image
ALÉATOIRE ; toutes les lignes de la trame se comparent ensuite au pixel. Deux formes de ligne : ordinaire
(160 octets) et bordures ouvertes (230 octets, stabilisateur). Aucune démo n'entre en jeu.

La loi : le compteur est une bascule que chaque LOAD incrémente. Écrit, il repart de la nouvelle valeur ; les
mots RESTANTS de la ligne viennent de là, puis LINEWID s'ajoute. Après le dernier mot, plus rien ne s'ajoute.
[B] Atari, STE Developer Addendum, 25 mai 1989, « Video Modifications » : l'écriture agit aussitôt.

Échelon `rtl`, grade D. La colonne 408 et les suivantes sont exclues sur les lignes de 230 octets : NeoST y
suit un relevé OSSC d'un vrai STE [A], que le modèle contredit d'un pixel.

  python3 tools/run_stcpu_counter_write.py [--jobs 4]

Code 0 si tout concorde, 1 sinon, 77 sans verilator ou sans RTL.

(c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test.
"""
import argparse
import shutil
import struct
import sys
from concurrent.futures import ThreadPoolExecutor

import run_stcpu_shifter as base
from make_stcpu_raster import LINE, NOP, PALETTE, SCREEN, SCREEN_ROM
from make_stcpu_rom import P, ROM, movebi
from run_stcpu_shifter import F50, F60, HI, LO, WORDS, builder

LINES, CUT = 44, 24                         # lignes du programme ; celle qui porte les écritures
TARGET = SCREEN + 0x3000
BORDER = [(0, HI), (8, LO), (376, F60), (384, F50), (444, HI), (456, LO)]
# Date de l'écriture de $FF8209, en cycles de la ligne. Les autres octets partent 16, 32 et 48 cycles plus tôt.
ORDINARY = (104, 164, 220, 260, 304, 364, 368, 372, 376, 380, 384, 392)
# Entre deux bascules, une seule écriture tient : l'octet bas.
OPEN = (164, 304, 400, 408, 416, 424)


def program(shape: str, job: tuple) -> bytes:
    date, linewid, delta = job
    opened = shape == "230 octets"
    target = TARGET + delta
    values = [(0x8209, target & 0xFF)]
    if not opened:
        values = [(0x820F, linewid), (0x8205, target >> 16), (0x8207, (target >> 8) & 0xFF)] + values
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
    for k, (_, v) in enumerate(values):
        movebi(p, v, 0x7000 + k)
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
    movebi(p, 0, 0xFF8265)                     # 20 cycles de plus : le modèle recharge le compteur après la VBL
    movebi(p, 0, 0xFF820F)
    p.w(0x41F9).l(0x7000)
    p.label("sync")                            # calage sans gigue, cf. make_stcpu_raster.py
    p.w(0x1012)
    p.b8(0x6700, "sync")
    p.w(0x7420, 0x9400, 0xE56E)
    p.w(*([NOP] * ((11 * LINE + 352) // 4)))
    events = [(n * LINE + at, 8, [op]) for n in range(LINES) for at, op in (BORDER if opened else ())]
    first = date - 16 * (len(values) - 1) - 4   # move.b (a0)+,abs.w écrit 4 cycles plus tard que move.b dN,(aN)
    events += [(CUT * LINE + first + 16 * k, 16, [0x11D8, a]) for k, (a, _) in enumerate(values)]
    now = 0
    for at, length, code in sorted(events):
        assert at >= now
        p.w(*([NOP] * ((at - now) // 4)))
        p.w(*code)
        now = at + length
    p.w(*([NOP] * ((LINES * LINE - now) // 4)))
    movebi(p, 0, 0xFF820F)
    p.w(0x4EF9).addr("frame")
    p.label("vbl")
    p.w(0x4E73)
    image = bytearray(p.done_dbra())
    assert len(p.c) < SCREEN_ROM
    image += bytes(max(0, SCREEN_ROM + 2 * len(WORDS) - len(image)))
    image[SCREEN_ROM:SCREEN_ROM + 2 * len(WORDS)] = struct.pack(f">{len(WORDS)}H", *WORDS)
    return bytes(image)


def verdict(job) -> tuple[str, bool]:
    shape, (date, linewid, delta) = job
    rows = base.capture(job)
    last = 408 if shape == "230 octets" else 416
    wrong = {y: n for y, (model, neost) in rows.items()
             if (n := sum(a is not None and a != b for a, b in zip(model[:last], neost[:last])))}
    lit = sum(any(c not in (None, 0) for c in neost) for _, neost in rows.values())
    name = f"{shape:<10} octet bas au cycle {date:3d}, LINEWID {linewid}, adresse +{delta:<3d}"
    if lit < 190:
        return f"{name} : image absente ({lit} lignes)", False
    return f"{name} : {f'{len(wrong)} ligne(s) fausse(s) {list(wrong.items())[:4]}' if wrong else 'image identique'}", not wrong


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--jobs", type=int, default=4)
    a = ap.parse_args()
    if not shutil.which("verilator"):
        print("SKIP — écriture du compteur vidéo du STE : verilator absent")
        return 77
    if not (builder.FX / "fx68k.sv").exists() or not (builder.G / "tb" / "ste_tb.v").exists():
        print("SKIP — écriture du compteur vidéo du STE : RTL absents (tools/setup_silicon_refs.sh)")
        return 77
    if not builder.BINARY.exists():
        builder.build()
    base.program = program
    jobs = [("160 octets", (d, lw, n)) for d in ORDINARY for lw, n in ((0, 0), (3, 4))]
    jobs += [("230 octets", (d, 0, n)) for d in OPEN for n in (0, 98)]
    bad = 0
    with ThreadPoolExecutor(a.jobs) as pool:
        for text, ok in pool.map(verdict, jobs):
            bad += not ok
            print(f"  {'OK   ' if ok else 'ÉCART'} {text}", flush=True)
    print(f"{'PASS' if not bad else 'FAIL'} — compteur vidéo du STE réécrit en pleine ligne, {len(jobs)} cas, {bad} écart(s)")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
