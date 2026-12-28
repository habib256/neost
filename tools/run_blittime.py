#!/usr/bin/env python3
"""BLITTIME d'Anima sur Mega STE : les 390 durées de NeoST contre celles de la machine de DarkLord.

[A] DarkLord, Mega STE, TOS 2.06, 60 Hz (Atari-Forum p504508, 8 novembre 2026). Trois modes : 8 MHz, 16 MHz
sans cache, 16 MHz avec cache. Durées en coups du MFP (12 288 par seconde) pour 16 384 passes.
"""
import os
import subprocess
import sys
import tempfile
import zipfile
from collections import defaultdict
from pathlib import Path

from suite_result import report_cases

ROOT = Path(__file__).resolve().parents[1]
HEADLESS = Path(os.environ.get("NEOST_HEADLESS", ROOT / "build" / "neost-headless"))
MEDIA = ROOT / "disks" / "etalons" / "blittime"
ROM = ROOT / "roms" / "tos206us.img"
MODES = ("8 MHz", "16 MHz sans cache", "16 MHz avec cache")
# Écarts admis, en %. Interruptions minimales : 0,08 % au pire au 2026-12-28, un coup du MFP sur les durées courtes.
# Sous TOS, les interruptions tombent autrement d'un essai à l'autre : 0,33 %.
TOLERANCE = {1: 0.15, 0: 0.6}


def cases(text):
    rows = {}
    for line in text.splitlines():
        fields = line.split()
        if fields[:1] == ["CASE"] and fields[1] != "mode":
            v = [int(x, 16) for x in fields[1:]]
            rows[v[0], v[2], v[3]] = {"policy": v[1], "kind": v[4], "rows": v[5], "nops": v[6], "counts": v[8], "bad": v[11]}
    return rows


def main():
    if not ROM.exists():
        print(f"SKIP: {ROM.name} missing")
        return report_cases(0, 1)
    with zipfile.ZipFile(MEDIA / "BLIT.ZIP") as archive:
        reference = cases(archive.read("BLITTIME.TXT").decode("latin-1"))
    with tempfile.TemporaryDirectory(prefix="neost-blittime-") as tmp:
        drive = Path(tmp) / "c"
        with zipfile.ZipFile(MEDIA / "BLITTIME.ZIP") as archive:
            for name in ("BLITTIME.TOS", "BUILD.JSN"):
                drive.mkdir(exist_ok=True)
                (drive / name).write_bytes(archive.read(name))
        subprocess.run([HEADLESS, ROM, "--machine", "megaste", "--mem", "4m", "--no-disk", "--gemdos", drive,
                        "--auto", "C:\\BLITTIME.TOS", "--frames", "52000"], check=True, capture_output=True, timeout=1800)
        report = drive / "BLITTIME.TXT"
        measured = cases(report.read_text(encoding="latin-1")) if report.exists() else {}
    if set(measured) != set(reference) or len(reference) != 390:
        print(f"FAIL: {len(measured)} lignes, {len(reference)} attendues")
        return 1
    # Moyenne des deux répétitions : le compteur du MFP a un coup d'incertitude.
    groups = defaultdict(list)
    for key, row in reference.items():
        groups[key[0], row["policy"], key[2]].append((measured[key]["counts"], row["counts"], measured[key]["bad"]))
    bad = 0
    worst = defaultdict(float)
    for (mode, policy, profile), values in sorted(groups.items()):
        neost, iron = (sum(v[i] for v in values) for i in (0, 1))
        gap = 100 * (neost - iron) / iron
        if abs(gap) > abs(worst[mode, policy]):
            worst[mode, policy] = gap
        if abs(gap) > TOLERANCE[policy] or any(v[2] for v in values):
            bad += 1
            print(f"  FAIL {MODES[mode]}, profil {profile} : fer {iron / 2:.1f}, NeoST {neost / 2:.1f} ({gap:+.2f} %)")
    for (mode, policy), gap in sorted(worst.items()):
        print(f"  {MODES[mode]:18} {'interruptions minimales' if policy else 'interruptions de TOS':24} pire écart {gap:+.2f} %")
    print(f"BLITTIME : {len(groups)} profils, {bad} hors tolérance")
    return report_cases(1, 0) or int(bad > 0)


if __name__ == "__main__":
    sys.exit(main())
