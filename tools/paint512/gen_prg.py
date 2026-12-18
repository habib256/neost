#!/usr/bin/env python3
"""Générer src/util/SpectrumDiskPrg.inc avec VASM (variable VASM facultative)."""

import argparse
import os
import struct
import subprocess
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUTPUT = ROOT / "src/util/SpectrumDiskPrg.inc"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Check the generated include")
    args = parser.parse_args()
    local_vasm = ROOT / "neostmegademo/.local/vasmm68k_mot"
    vasm = Path(os.environ.get("VASM", str(local_vasm) if local_vasm.is_file() else "vasmm68k_mot"))
    if vasm.is_file():
        vasm = vasm.resolve()
    with tempfile.TemporaryDirectory() as tmp:
        binary = Path(tmp) / "afficheur.bin"
        subprocess.run(
            [str(vasm), "-quiet", "-m68000", "-Fbin", "-noesc", "-no-opt",
             "-o", str(binary), "Afficheur.s"], cwd=HERE, check=True,
        )
        data = binary.read_bytes()
    magic, text, payload, _, _, _, _, absolute = struct.unpack_from(">H6IH", data)
    if (magic, text, payload, absolute) != (0x601A, len(data) - 28, 51104, 1):
        parser.exit(1, "Invalid Spectrum 512 PRG template header\n")
    lines = ["// Généré par tools/paint512/gen_prg.py. Ne pas modifier.\n"]
    for offset in range(0, len(data), 12):
        lines.append("    " + " ".join(f"0x{byte:02x}," for byte in data[offset:offset + 12]) + "\n")
    source = "".join(lines).encode()
    if args.check:
        if not OUTPUT.is_file() or OUTPUT.read_bytes() != source:
            parser.exit(1, "SpectrumDiskPrg.inc is out of date\n")
    else:
        OUTPUT.write_bytes(source)


if __name__ == "__main__":
    main()
