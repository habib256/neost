#!/usr/bin/env python3
"""Dossier de terrain pour un STE PAL et un Falcon030 de série, sans résultat prérempli."""
import argparse
import csv
import hashlib
from pathlib import Path
import zipfile

from run_ossc_overscan import hardware_disk

DSP_SHA = "cf5c05dfd2f564172d7319b6c403e87b37a1208dfe1ea5115470101eae1c362e"


def prepare(folder, archive):
    if hashlib.sha256(archive.read_bytes()).hexdigest() != DSP_SHA:
        raise ValueError("Expected the original DSPBench 3.0b archive")
    with zipfile.ZipFile(archive) as source:
        bench = source.read("dspbench.tos")
    folder.mkdir(parents=True, exist_ok=False)
    (folder / "DSPBENCH.TOS").write_bytes(bench)
    for vertical, filename in enumerate(("OSSC224.ST", "OSSCVERT.ST")):
        (folder / filename).write_bytes(hardware_disk(vertical=bool(vertical)))
    with (folder / "FALCON.csv").open("w", newline="") as out:
        rows = csv.writer(out)
        rows.writerow(["cache_D", "direction", "bits", "format", "MB_per_s", "CACR", "video",
                       "board", "TOS", "operator", "date", "capture", "bus_trace"])
        for cache in ("on", "off"):
            for direction in ("TX", "RX"):
                for width, fmt in ((8, "bytes"), (16, "words"), (24, "longs"), (24, "packed")):
                    if direction == "RX" and fmt == "packed":
                        continue  # DSPBench 3.0b ne propose que TX pour ce format.
                    rows.writerow([cache, direction, width, fmt] + [""] * 9)
    with (folder / "STE.csv").open("w", newline="") as out:
        rows = csv.writer(out)
        rows.writerow(["probe", "operator", "date", "board", "OSSC_settings", "capture",
                       "ST_LOW_width_px", "x_ST_LOW", "x_green_wide", "x_green_above",
                       "top_lines", "graphics_lines", "bottom_lines", "return_to_black", "bus_trace"])
        for name in ("OSSC224", "OSSCVERT"):
            rows.writerow([name] + [""] * 14)
    files = sorted(folder.glob("*.ST")) + [folder / "DSPBENCH.TOS"]
    (folder / "SHA256.txt").write_text("".join(
        f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n" for p in files))
    print(f"Prepared {folder}. No physical measurement recorded.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="dspb300b.zip")
    parser.add_argument("folder", type=Path, help="New folder (never overwrite recordings)")
    args = parser.parse_args()
    prepare(args.folder, args.archive)
