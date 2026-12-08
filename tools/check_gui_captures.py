#!/usr/bin/env python3
"""Vérifie la sortie du GUI quand une de ses deux captures PPM échoue."""
from pathlib import Path
import subprocess
import sys
import tempfile


def main(gui: str) -> int:
    root = Path(__file__).resolve().parent.parent
    with tempfile.TemporaryDirectory(prefix="neost-gui-capture-") as tmp:
        work = Path(tmp)
        absent = work / "missing"
        for bad_window in (False, True):
            shot = (work if bad_window else absent) / "screen.ppm"
            prefix = (absent if bad_window else work) / "win"
            window = Path(f"{prefix}00000.ppm")
            expected_error = f"FAILED window shot {window}" if bad_window else f"FAILED shot {shot}"
            result = subprocess.run([gui, "roms/etos192us.img", "disks/diskA.st",
                                     "--no-config", "--run-frames", "2", "--shot", str(shot),
                                     "--shot-window", str(prefix), "1", "1"],
                                    cwd=root, capture_output=True, text=True, timeout=60)
            saved = shot if bad_window else window
            if result.returncode != 1 or expected_error not in result.stderr or not saved.is_file():
                print(f"ÉCHEC : {expected_error}, code {result.returncode}, "
                      f"autre capture présente : {saved.is_file()}\n{result.stderr}")
                return 1
    print("OK : chaque capture refusée donne le chemin en erreur et préserve l’autre sortie.")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
