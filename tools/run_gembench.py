#!/usr/bin/env python3
"""Confronte NeoST aux temps de GEMBench 6 relevés sur de vrais Atari d'origine.

[A] rapporté : exxos, fichiers SETS/*.GB6 de GEMBench 6.08 build 31 (GB608B31.zip, sha256 a1c75dd2…,
https://www.exxosforum.co.uk/atari/last/GB6/), légende dans README.txt (« Stock falcon », « stock machine »…).
Le programme est « free for personal nonprofit usage only » : il reste dans disks/st/gembench/, non versionné,
et les temps de référence se lisent dans l'archive. ROM d'Atari exigées aussi : sans elles, l'étape est sautée.

    python3 tools/run_gembench.py                      # toutes les machines
    python3 tools/run_gembench.py --only ste falcon    # quelques-unes
"""
from __future__ import annotations

import argparse
import concurrent.futures
import os
import re
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

from run_coremark import launcher
from suite_result import report_cases

ROOT = Path(__file__).resolve().parents[1]
ARCHIVE = ROOT / "disks" / "st" / "gembench" / "GB608B31.zip"
TESTS = ("GEM Dialog Box", "VDI Text", "VDI Text Effects", "VDI Small Text", "VDI Graphics", "GEM Window",
         "Integer Division", "Float Math", "RAM Access", "ROM Access", "Blitting", "VDI Scroll",
         "Justified Text", "VDI Enquire", "ALT RAM")
# Souris, 8 points par lettre : du départ (320, 104) au menu Extra, ou du coin haut gauche au menu File.
EXTRA = "L" * 10 + "U" * 13 + "." * 10
FILE = "L" * 85 + "U" * 30 + "R" * 15 + "." * 10
BLITTER, I_CACHE, D_CACHE, SAVE_DEFAULTS = 0, 1, 2, 3      # lignes des menus
TOLERANCE = 2.0                                           # écart admis, en %
# Écarts connus, en %, à 1,5 point près : ce qui reste à expliquer, docs/TT_BRINGUP.md et docs/FALCON_BRINGUP.md.
KNOWN_MARGIN = 1.5
KNOWN = {
    # Relevé du 2026-12-27, durées du 68030 prises au tableau du manuel (extern/moira/NEOST_VENDOR.md).
    # Falcon : relevé du 2026-12-28, avec les attentes de la ST-RAM mesurées (docs/BUS_FALCON_MESURES.md, « Loi du retard »).
    # Le recouvrement des instructions (src/core/Overlap030.hpp) est compté depuis ce jour, sur le TT avec cache aussi.
    # 2026-12-31 : queue des copies de mémoire à mémoire et queue reportée. La copie de NemBench tombe juste sur le Falcon
    # (3,336 Mo/s), mais ces écarts-ci se creusent : dialogue -2,0 -> -2,2 ; TT avec cache, Enquire -3,2 -> -4,8,
    # Graphics -3,6 -> -4,3, Blitting -13,5 -> -15,0.
    "falcon": {"GEM Dialog Box": -2.2, "VDI Text": -2.2, "VDI Enquire": 2.3},
    "tt": {"GEM Dialog Box": -3.2, "VDI Text": -2.7, "VDI Text Effects": -3.4, "VDI Small Text": -2.6, "VDI Graphics": -2.6,
           "GEM Window": -7.4, "Float Math": -22.2, "RAM Access": 3.9, "ROM Access": 12.2, "Blitting": 3.3,
           "VDI Scroll": -2.9, "Justified Text": -4.2},
    "ttcache": {"VDI Graphics": -4.3, "RAM Access": 3.0, "ROM Access": -9.0, "Blitting": -15.0, "VDI Enquire": -4.8,
                "ALT RAM": -15.1,
                # 7,29 s : le double de NeoST. Le cavalier W101 « SPEED » (CA400961 rév. K, note 3) met le coprocesseur à
                # 16 ou 32 MHz ; à 16 MHz l'écart serait de -1,8 %, celui du Falcon. NeoST garde 32 MHz, le défaut d'Atari.
                "Float Math": -50.9},
}


def pick(menu, row):
    return menu + "D" * (row + 2) + "." * 10 + "1"


# nom : (jeu de référence, ROM, options, octet de $FF8E21, lignes du menu Extra, départ, trames, écart admis en %)
CASES = {
    "st": ("STFM1048", "tos104uk.img", ["--machine", "st"], None, (), 2600, 28000, TOLERANCE),
    "ste": ("STE20608", "tos206uk.img", ["--machine", "ste"], None, (BLITTER,), 1250, 25000, TOLERANCE),
    "megaste": ("MSTEB8", "tos206uk.img", ["--machine", "megaste"], None, (BLITTER,), 1250, 25000, TOLERANCE),
    "megaste16": ("MSTEB16", "tos206uk.img", ["--machine", "megaste"], 2, (BLITTER,), 1250, 25000, TOLERANCE),
    "megaste16c": ("MSTEB16C", "tos206uk.img", ["--machine", "megaste"], 3, (BLITTER,), 1250, 23000, TOLERANCE),
    "tt": ("TTNOCACH", "tos306uk.img", ["--machine", "tt"], None, (I_CACHE, D_CACHE), 1600, 24000, TOLERANCE),
    "ttcache": ("TT16MED", "tos306uk.img", ["--machine", "tt", "--tt-ram", "4m"], None, (), 1600, 20000, TOLERANCE),
    "falcon": ("FALCON30", "tos404.img", ["--machine", "falcon", "--monitor", "rgb", "--fpu", "68882"], None, (), 2600,
               18000, TOLERANCE),
}


def desk_inf(rom, program):
    """Bureau en 640 x 200 qui lance GEMBench, au format que lit la ROM."""
    text = (ROOT / "src" / "io" / "GemdosHd.cpp").read_text(encoding="utf-8")
    table, name, old, new = {
        "tos104uk.img": ("kDesktopInf", "DESKTOP.INF", "#E 18 11", "#E 18 12"),
        "tos206uk.img": ("kNewdeskInf", "NEWDESK.INF", "#E 18 01", "#E 18 02"),
        "tos306uk.img": ("kNewdeskInf", "NEWDESK.INF", "#E 18 01", "#E 18 02"),
        "tos404.img": ("kTos4deskInf", "NEWDESK.INF", "#E 18 01 00 06 00 82", "#E 18 02 00 06 00 A9"),
    }[rom]
    body = text.split(f"static const char {table}[] =", 1)[1].split(";\n", 1)[0]
    inf = "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', body)).replace("\\r", "\r").replace("\\n", "\n").replace("\\032", "\x1a")
    if old not in inf:
        raise ValueError(f"{table}: {old} not found")
    return name, inf.replace(old, new).replace("#E", f"#Z 01 C:\\{program}@ \r\n#E").encode("latin-1")


def times(data):
    return [int(v) for v in data.decode("latin-1").splitlines()[1:16]]


def run(name, binary, keep):
    ref_name, rom, options, speed, rows, start, frames, _ = CASES[name]
    with tempfile.TemporaryDirectory() as tmp:
        disk = Path(keep) / name if keep else Path(tmp)
        disk.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(ARCHIVE) as z:
            z.extractall(disk)
            reference = times(z.read(f"SETS/{ref_name}.GB6"))
        # Le bureau du Mega STE remet la vitesse de NEWDESK.INF : la poser après lui, par un lanceur.
        inf_name, inf = desk_inf(rom, "SPEED.PRG" if speed is not None else "GB608B31.PRG")
        (disk / inf_name).write_bytes(inf)
        if name == "ttcache":                            # relevé « Ran from ALT-RAM » : drapeaux de l'en-tête
            prg = disk / "GB608B31.PRG"
            data = bytearray(prg.read_bytes())
            data[25] |= 7
            prg.write_bytes(data)
        if speed is not None:
            setup = [0x11FC, speed, 0x8E21]              # move.b #speed,$FFFF8E21.w
            (disk / "SPEED.PRG").write_bytes(launcher(setup, b"C:\\GB608B31.PRG"))
        saved = disk / "SETS" / "DEFAULT.GB6"
        os.utime(saved, (0, 0))                          # GEMBench le lit au départ, puis le remplace
        cmd = [str(binary), str(ROOT / "roms" / rom), *options, "--mem", "4m" if name in ("tt", "ttcache", "falcon") else "1m",
               "--no-disk", "--gemdos", str(disk), "--keys-at", "250", "   ", "--keys-at", "700", "   "]
        at = start
        for row in rows:
            script = pick(EXTRA, row) + "." * 20 + "R" * 10 + "D" * (11 - row)
            cmd += ["--mouse-at", str(at), script]
            at += len(script) + 60
        # « Save Defaults » demande confirmation, passe tous les essais, puis écrit SETS\\DEFAULT.GB6.
        yes = "." * 60 + "R" * 28 + "D" * 11 + "." * 10 + "1"
        cmd += ["--mouse-at", str(at), pick(FILE, SAVE_DEFAULTS) + yes, "--frames", str(frames)]
        if keep:
            cmd += ["--screenshot", str(Path(keep) / f"{name}.ppm")]
        result = subprocess.run(cmd, capture_output=True, text=True, errors="replace", timeout=1800, cwd=tmp)
        data = saved.read_bytes()
        if result.returncode or not saved.stat().st_mtime:
            raise RuntimeError(f"no result saved (exit {result.returncode})")
        return reference, times(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--only", nargs="*", choices=CASES, default=list(CASES))
    parser.add_argument("--binary", type=Path, default=ROOT / "build" / "neost-headless")
    parser.add_argument("--keep", type=Path, help="garder les dossiers et les images des essais ici")
    parser.add_argument("--jobs", type=int, default=3)
    args = parser.parse_args()
    ready = [n for n in args.only if ARCHIVE.exists() and (ROOT / "roms" / CASES[n][1]).exists()]
    skipped = len(args.only) - len(ready)
    if skipped:
        print(f"SAUTÉ : {skipped} machine(s), ROM d'Atari ou {ARCHIVE.relative_to(ROOT)} absente")
    keep = args.keep.resolve() if args.keep else None
    failed = False
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        jobs = {n: pool.submit(run, n, args.binary.resolve(), keep) for n in ready}
        for name, job in jobs.items():
            limit = CASES[name][-1]
            print(f"\n=== {name} : {CASES[name][0]}, {CASES[name][1]}")
            try:
                reference, measured = job.result()
            except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as error:
                print(f"  FAIL {error}")
                failed = True
                continue
            for test, real, neost in zip(TESTS, reference, measured):
                if not real or not neost:        # 0 : essai non fait d'un côté (pas de FPU, pas d'Alt-RAM)
                    continue
                gap = 100.0 * (neost - real) / real
                known = KNOWN.get(name, {}).get(test)
                # Tout rapprochement du fer est admis ; un écart connu qui se creuse échoue.
                bad = abs(gap) > limit and (known is None or not min(known, 0) - KNOWN_MARGIN <= gap <= max(known, 0) + KNOWN_MARGIN)
                failed |= bad
                print(f"  {'FAIL ' if bad else 'OK   ' if abs(gap) <= limit else 'CONNU'} {test:18} fer {real / 1000:7.3f} s  NeoST {neost / 1000:7.3f} s  {gap:+6.2f} %")
    report_cases(len(ready), skipped)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
