#!/usr/bin/env python3
"""Fabrique un disque Ocean neuf pour le paquet Web. Aucun disque personnel n’est lu."""

import argparse
import gzip
from pathlib import Path
import shutil
import tempfile

from workstation import ROOT, install


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--offline", action="store_true")
    args = parser.parse_args()
    output = ROOT / "wasm"
    output.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as work:
        profile = Path(work) / "Ocean"
        install(argparse.Namespace(profile=profile, theme="ocean", cache=ROOT / "build/os-media",
                                   mint=None, fvdi=None, offline=args.offline), web=True)
        with tempfile.TemporaryDirectory(dir=output) as stage:
            packed = Path(stage) / "ocean.img.gz"
            with (profile / "workstation.img").open("rb") as src, gzip.open(packed, "wb", compresslevel=6) as dst:
                shutil.copyfileobj(src, dst)
            packed.replace(output / packed.name)


if __name__ == "__main__":
    main()
