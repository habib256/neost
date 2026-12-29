#!/usr/bin/env python3
"""Sonde sans pilote des registres RTL8019AS. --check vérifie une copie sous EmuTOS."""
import argparse
from pathlib import Path
import struct
import subprocess
import tempfile

from make_usatan_test import build_floppy

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Boot a temporary floppy copy on NeoST")
    args = parser.parse_args()
    output = ROOT / "tests/out/netusbee_regs"
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        obj = work / "regs.o"
        binary = work / "regs.bin"
        subprocess.run(["m68k-elf-as", "-m68000", ROOT / "tools/netusbee_regs.s", "-o", obj], check=True)
        if b"R_68K_" in subprocess.check_output(["m68k-elf-objdump", "-r", obj]):
            raise RuntimeError("Probe must be position independent")
        subprocess.run(["m68k-elf-objcopy", "-O", "binary", "-j", ".text", obj, binary], check=True)
        code = binary.read_bytes()
        prg = struct.pack(">H6IH", 0x601A, len(code), 0, 0, 0, 0, 0, 0) + code + bytes(4)
        (output / "NETREGS.PRG").write_bytes(prg)
        disk = build_floppy(prg, "NETREGS")
        (output / "NETREGS.ST").write_bytes(disk)
        print(output)
        if not args.check:
            return

        # Témoins du modèle uniquement. Aucun de ces octets ne constitue une mesure.
        for card, result in (("--netusbee", b"21 80 00 00 00 00\r\n9346CR CONFIG0..4 INTR\r\n00 00 80 00 00 00 00"),
                             (None, b"FF -- -- -- -- --\r\n9346CR CONFIG0..4 INTR\r\n-- -- -- -- -- -- --")):
            image = work / "boot.st"
            image.write_bytes(disk)
            dump = work / "ram"
            cmd = [ROOT / "build/neost-headless", ROOT / "roms/etos192uk.img", "--machine", "st",
                   "--mem", "1m", "--disk", image, "--frames", "650", "--dump-at", "649", "0", "1048576", dump]
            if card:
                cmd.append(card)
            subprocess.run(cmd, check=True, cwd=work, timeout=90)
            if result not in dump.read_bytes():
                raise RuntimeError(f"Unexpected probe report ({card})")
            print(f"PASS {card or 'no card'}")


if __name__ == "__main__":
    main()
