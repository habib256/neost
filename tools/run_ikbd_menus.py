#!/usr/bin/env python3
"""Menus avec la ROM HD6301. Empreintes NeoST inspectées, sans verdict matériel."""
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from suite_result import report_cases

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
TOS = ROOT / "roms/tos102fr.img"
MCU = ROOT / "roms/ikbd.rom"
MOUSE = ["--mouse-at", "2000", "RRRRRRRRDDDDDDDD"]
# Avant et après l'entrée : pointeur déplacé, liste défilée, boule descendue.
CASES = [
    ("Froggies Over The Fence - Disk A", 2000, 2500, MOUSE,
     "bd6b612d8a2fb9d9e6a706281032ffc0acd372dcdeb9032b875e38e14acab315",
     "c61c2f4b978b03c99253f7f089c68f1b8cf82e5bc945ee6ce9275c2a3adda2df"),
    ("Dragonnels Demo", 2000, 2500, MOUSE,
     "ffbdb9c1e526c85fe3944c65e58ab34e195c12076778214fedd5bdb1765084ad",
     "be5e6b2b0c8a5d0fe59ee0cbc584d069d970b26b0450dc9ee9dbbc03c4ac0fdc"),
    ("Transbeauce 2 - Disk A", 6400, 6800,
     ["--scancode-at", "3500", "39", "--scancode-at", "4100", "39", "--joy-script", "6500", "D*20 F*5"],
     "6634c7ef716007de29bb8332989e2bc4fd086c669e6de706c55039dbba78ca5f",
     "20cc74df93155db18d7ec8639302b70d31bbbebf607e6d9ac206570d27d04832"),
]


def main():
    ran = failed = 0
    for name, start, end, inputs, menu, response in CASES:
        disk = ROOT / "disks/st/demos" / (name + ".msa")
        missing = [p.name for p in (TOS, MCU, disk) if not p.is_file()]
        if missing:
            print(f"SKIP {name}: missing {', '.join(missing)}")
            continue
        ran += 1
        with tempfile.TemporaryDirectory() as work:
            copy = shutil.copyfile(disk, Path(work) / "demo.msa")
            cmd = [BIN, TOS, "--machine", "st", "--mem", "1m", "--disk", copy, "--ikbd-rom", MCU,
                   "--scancode-at", "850", "39", "--key-hold", "10" if inputs == MOUSE else "16",
                   *inputs, "--frames", str(end), "--shot-from", str(start),
                   "--shot-every", str(end-start), "menu"]
            run = subprocess.run(cmd, cwd=work, capture_output=True, text=True, timeout=600)
            ok = not run.returncode and "CPU halted" not in run.stderr
            for frame, expected in ((start, menu), (end, response)):
                shot = Path(work) / f"menu{frame:05}.ppm"
                if not shot.exists() or hashlib.sha256(shot.read_bytes()).hexdigest() != expected:
                    print(f"Missing or different checkpoint at frame {frame}")
                    ok = False
            if not ok:
                print(run.stderr[-500:])
                failed += 1
            print("PASS" if ok else "FAIL", name, flush=True)
    report_cases(ran, len(CASES)-ran)
    return int(bool(failed)) if ran else 77


if __name__ == "__main__":
    sys.exit(main())
