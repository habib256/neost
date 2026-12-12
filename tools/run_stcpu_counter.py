#!/usr/bin/env python3
"""Compteur vidéo du STE pendant une ligne à bordure gauche ouverte : NeoST contre fx68k + GSTMCU.

Un programme de 68000 pose une impulsion haute résolution à une date de la ligne, avec ou sans
préchargement ($FF8265, ou mode 336 px), puis lit $FF8205/07/09 après un délai. Le même programme
tourne sur fx68k et le GSTMCU transcrit du schéma Atari ST-4081 (gstmcu.v @ 4a6db7cc), puis sur NeoST.
Échelon `rtl` [D-RTL] : le schéma est d'Atari, sa transcription est d'un tiers, et aucune mesure sur
un STE n'a encore confirmé ces valeurs [F]. Une mesure précise l'emporterait.

  python3 tools/run_stcpu_counter.py [--step 48] [--jobs 4]

Code 0 si toutes les lectures sont égales, 1 sinon, 77 sans verilator ou sans RTL.

(c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import build_stcpu_bench as builder  # noqa: E402
from make_stcpu_raster import LINE, NOP, SCREEN  # noqa: E402
from make_stcpu_rom import P, movebi  # noqa: E402

HEADLESS = ROOT / "build" / "neost-headless"
FRAMES = 9
LONG, SHORT = 352, 348          # dates d'impulsion : retrait gauche long (+26), court du STE (+20)
NONE, FINE, WIDE = 0, 1, 2      # sans préchargement, scroll fin, mode 336 px
CASES = [("ligne ordinaire", 0, NONE, LONG), ("ligne ordinaire, scroll fin", 0, FINE, LONG),
         ("ligne ordinaire, 336 px", 0, WIDE, LONG),
         ("retrait long", 1, NONE, LONG), ("retrait long, scroll fin", 1, FINE, LONG),
         ("retrait long, 336 px", 1, WIDE, LONG),
         ("retrait court", 1, NONE, SHORT), ("retrait court, scroll fin", 1, FINE, SHORT),
         ("retrait court, 336 px", 1, WIDE, SHORT)]


def program(pulse: int, preload: int, date: int, wait: int) -> bytes:
    p = P()
    p.w(0x46FC, 0x2700)
    p.w(0x4FF9).l(0x8000)
    movebi(p, 0x0A, 0xFF8001)
    movebi(p, SCREEN >> 16, 0xFF8201)
    movebi(p, (SCREEN >> 8) & 0xFF, 0xFF8203)
    movebi(p, SCREEN & 0xFF, 0xFF820D)
    movebi(p, 0, 0xFF8260)
    movebi(p, 0, 0xFF820A)
    p.w(0x21FC).addr("vbl"); p.w(0x0070)
    for _ in range(3):
        p.w(0x4E72, 0x2300)
    movebi(p, 2, 0xFF820A)                     # 50 Hz
    for _ in range(2):
        p.w(0x4E72, 0x2300)
    p.w(0x45F9).l(0xFF8209)                    # lea $FF8209,a2
    p.w(0x47F9).l(0xFF8260)                    # lea $FF8260,a3
    p.w(0x7802, 0x7A00)                        # moveq #2,d4 ; moveq #0,d5
    p.w(0x49F9).l(0x20000)                     # lea résultat,a4
    p.label("frame")
    p.w(0x4E72, 0x2300)
    p.w(0x46FC, 0x2700)
    movebi(p, 0, 0xFF8265)                     # le calage se fait sur une ligne sans scroll
    p.label("sync")                            # calage sans gigue, cf. make_stcpu_raster.py
    p.w(0x1012)
    p.b8(0x6700, "sync")
    p.w(0x7420, 0x9400, 0xE56E)
    p.w(*([NOP] * (8 * LINE // 4)))
    movebi(p, 1 if preload else 0, 0xFF8265)   # 20 cycles
    if preload == WIDE:
        movebi(p, 0, 0xFF8264)
    p.w(*([NOP] * ((2 * LINE - (40 if preload == WIDE else 20)) // 4)))
    p.w(*([NOP] * (date // 4)))
    p.w(*((0x1684, 0x1685) if pulse else (NOP, NOP)))   # move.b d4,(a3) ; move.b d5,(a3)
    p.w(*([NOP] * (wait // 4)))
    p.w(0x18B9).l(0xFF8205)                    # move.b $FF8205,(a4)
    p.w(0x1979).l(0xFF8207); p.w(1)
    p.w(0x1979).l(0xFF8209); p.w(2)
    movebi(p, 0, 0xFF8265)
    p.w(0x4EF9).addr("frame")
    p.label("vbl")
    p.w(0x4E73)
    return bytes(p.done_dbra())


def measure(job) -> tuple[int, int]:
    (_, pulse, preload, date), wait = job
    with tempfile.TemporaryDirectory() as tmp:
        rom, dump = Path(tmp) / "r.img", Path(tmp) / "x.bin"
        rom.write_bytes(program(pulse, preload, date, wait))
        subprocess.run([str(builder.BINARY), str(rom), str(FRAMES), "20000", "16", str(dump)], check=True,
                       capture_output=True, timeout=900, cwd=builder.BUILD,
                       env=dict(os.environ, NEOST_STCPU_VIDEO=str(Path(tmp) / "v.bin")))
        model = int.from_bytes(dump.read_bytes()[:3], "big")
        out = subprocess.run([str(HEADLESS), str(rom), "--machine", "ste", "--mem", "4m", "--frames", str(FRAMES),
                              "--no-disk", "--probe", "c=20000:4", "--probe-every", str(FRAMES)],
                             check=True, capture_output=True, text=True, timeout=300, cwd=ROOT).stdout
        found = re.findall(r"c=0x([0-9A-Fa-f]+)", out)
        return model, int(found[-1], 16) >> 8 if found else -1


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--step", type=int, default=48, help="pas du délai de lecture, multiple de 4")
    ap.add_argument("--jobs", type=int, default=4)
    a = ap.parse_args()
    if not shutil.which("verilator"):
        print("SKIP — compteur vidéo du STE : verilator absent")
        return 77
    if not (builder.FX / "fx68k.sv").exists() or not (builder.G / "tb" / "ste_tb.v").exists():
        print("SKIP — compteur vidéo du STE : RTL absents (tools/setup_silicon_refs.sh)")
        return 77
    if not builder.BINARY.exists():
        builder.build()
    waits = range(0, 460, a.step)
    jobs = [(c, w) for c in CASES for w in waits]
    with ThreadPoolExecutor(a.jobs) as pool:
        got = dict(zip(((c[0], w) for c, w in jobs), pool.map(measure, jobs)))
    wrong = 0
    for case in CASES:
        bad = {w: got[(case[0], w)] for w in waits if got[(case[0], w)][0] != got[(case[0], w)][1]}
        wrong += len(bad)
        detail = ", ".join(f"+{w}: {m:06X} / {n:06X}" for w, (m, n) in list(bad.items())[:4])
        print(f"  {'OK   ' if not bad else 'ÉCART'} {case[0]:<28} {len(waits) - len(bad)}/{len(waits)} {detail}")
    print(f"{'PASS' if not wrong else 'FAIL'} — compteur vidéo du STE, {len(jobs)} lectures, {wrong} écart(s)")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
