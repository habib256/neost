#!/usr/bin/env python3
"""Construit la sonde de synchronisation MFP et sa disquette AUTO avec GNU binutils."""
from pathlib import Path
import struct
import subprocess
import tempfile

from make_usatan_test import build_floppy


def main():
    source = Path(__file__).with_name("mfp_sync_probe.s")
    output = source.resolve().parents[1] / "tests/out/mfp_sync_probe"
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as work:
        obj = Path(work) / "probe.o"
        binary = Path(work) / "probe.bin"
        subprocess.run(["m68k-elf-as", "-m68000", source, "-o", obj], check=True)
        reloc = subprocess.check_output(["m68k-elf-objdump", "-r", obj])
        if b"R_68K_" in reloc:
            raise RuntimeError("Probe must be position independent")
        subprocess.run(["m68k-elf-objcopy", "-O", "binary", "-j", ".text", obj, binary], check=True)
        code = binary.read_bytes()
    header = struct.pack(">H6IH", 0x601A, len(code), 0, 0, 0, 0, 0, 0)
    prg = header + code + bytes(4)
    (output / "MFPSYNC.PRG").write_bytes(prg)
    (output / "MFPSYNC.ST").write_bytes(build_floppy(prg, "MFPSYNC"))
    print(output)


if __name__ == "__main__":
    main()
