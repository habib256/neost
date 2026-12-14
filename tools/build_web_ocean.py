#!/usr/bin/env python3
"""Fabrique un disque Ocean neuf pour le serveur Web local. Aucun disque personnel n’est lu."""

import argparse
import gzip
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--offline", action="store_true")
    args = parser.parse_args()
    output = ROOT / "wasm"
    output.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as work:
        profile = Path(work) / "Ocean"
        subprocess.run([sys.executable, ROOT / "tools/workstation.py", "install",
                        "--profile", profile, "--theme", "ocean"] + (["--offline"] if args.offline else []),
                       check=True)
        with tempfile.TemporaryDirectory(dir=output) as stage:
            packed = Path(stage) / "ocean.img.gz"
            with (profile / "workstation.img").open("rb") as src, gzip.open(packed, "wb", compresslevel=6) as dst:
                shutil.copyfileobj(src, dst)
            packed.replace(output / packed.name)


if __name__ == "__main__":
    main()
