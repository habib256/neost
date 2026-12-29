#!/usr/bin/env python3
"""Rejoue mmuupd0.prg de ljbk : jusqu'à quand une écriture en RAM change-t-elle la ligne en cours ?

[A] Paulo Simoes (ljbk), 1040 STF, Atari-Forum p=236067, 13 août 2013. Le programme rend gris les
16 derniers pixels de la ligne 1, puis les remet en blanc au cycle 384. Sur le vrai STF ils restent
gris ; la même écriture au cycle 380 les effacerait. La couleur 0 change ensuite au pixel 333.
Hatari et Steem échouaient tous deux à ce test.

Le programme est une pièce jointe réservée aux membres du forum : il reste dans extern/datasheets,
hors Git (sortie 77 s'il manque). Le cas « 380 » déplace un NOP dans une copie temporaire.

  python3 tools/check_ljbk_mmuupd.py            # quatre états de réveil

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
import hashlib
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

from check_ppm_nonuniform import parse_p6

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build/neost-headless"
ARCHIVE = ROOT / "extern/datasheets/atari-forum/02-Hardscroll/p236067/mmuupd0.zip"
SHA256 = "457e4483b93d461d91d5014f6f1e8244a0e975876b37e2fcc009482d8d94be04"
NOP, WRITE = bytes.fromhex("4e71"), bytes.fromhex("3685")   # move.w d5,(a3)
AT, NOPS = 0x2B0, 5                                          # cinq NOP, l'écriture, puis quatre NOP
X0 = 48                                                      # premier pixel actif du tampon de 416 px


def program(original, shift):
    body = NOP * (NOPS + shift) + WRITE + NOP * (4 - shift)
    if original[AT:AT + len(body)] != NOP * NOPS + WRITE + NOP * 4:
        raise ValueError("Unexpected program layout")
    return original[:AT] + body + original[AT + len(body):]


def run(files, prg, wake):
    with tempfile.TemporaryDirectory() as tmp:
        drive, shot = Path(tmp) / "c", Path(tmp) / "shot.ppm"
        drive.mkdir()
        for name, data in files.items():
            (drive / name).write_bytes(data)
        (drive / "MMUUPD.PRG").write_bytes(prg)
        subprocess.run([str(HEADLESS), str(ROOT / "roms/etos192uk.img"), "--machine", "st", "--mem", "1m",
                        "--no-disk", "--gemdos", str(drive), "--gemdos-ro", "--auto", "C:\\MMUUPD.PRG",
                        "--wakestate", str(wake), "--frames", "700", "--screenshot", str(shot)],
                       check=True, capture_output=True, timeout=600)
        return parse_p6(shot.read_bytes())


def main():
    if not ARCHIVE.exists():
        print(f"NOT RUN — {ARCHIVE.relative_to(ROOT)} absent")
        return 77
    if hashlib.sha256(ARCHIVE.read_bytes()).hexdigest() != SHA256:
        print("Unexpected archive", file=sys.stderr)
        return 1
    with zipfile.ZipFile(ARCHIVE) as z:
        members = {n: z.read(n) for n in z.namelist()}
    original = next(d for n, d in members.items() if n.lower().endswith(".prg"))
    files = {n: d for n, d in members.items() if not n.lower().endswith(".prg")}
    failed = 0
    for wake in (1, 2, 3, 4):
        for cycle, shift, grey in ((380, -1, False), (384, 0, True)):
            w, h, px = run(files, program(original, shift), wake)
            pixel = lambda x, y: px[(y * w + x) * 3:(y * w + x) * 3 + 3]
            # La ligne 1 est la seule dont la couleur 0 change entre les pixels 332 et 333.
            rows = [y for y in range(h) if pixel(X0 + 332, y) != pixel(X0 + 333, y)]
            ok = len(rows) == 1
            if ok:
                y, white = rows[0], pixel(X0 + 100, rows[0])
                tail = {pixel(X0 + x, y) for x in range(304, 320)}
                ok = len(tail) == 1 and (tail != {white}) == grey and pixel(X0 + 303, y) == white
            failed += not ok
            print(f"  {'OK' if ok else 'FAIL'} WS{wake} write at {cycle}: last 16 pixels "
                  f"{'grey' if grey else 'white'} expected, colour change at pixel 333")
    print(f"{8 - failed}/8 match the real STF")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
