#!/usr/bin/env python3
"""Sondes SCI, HI et SDMA sur Falcon030 de série. --check utilise une copie sous TOS 4.04."""
import argparse
from pathlib import Path
import struct
import subprocess
import tempfile

from make_usatan_test import build_floppy
from run_falcon_dsp import D56, HEADLESS, ROOT


def program():
    # [B] Motorola DSP56000/DSP56001 UM 1990 § 11.2 et annexe A.
    a = D56(org=0)
    pcc, scr, ssr, sccr, stxa, stx = 0x21, 0x30, 0x31, 0x32, 0x33, 0x34

    def pause():
        a.w.extend([0x0600A4, 0])  # REP #1024 / NOP, plus de deux trames à CD=0

    def sample(reg=ssr):
        a.w.append(0x084000 | (a.X0 << 8) | reg)  # MOVEP X:pp,X0
        a.wait(1)
        a.to_htx(a.X0)

    a.movep_imm(sccr, 0)
    a.movep_imm(scr, 2)
    a.movep_imm(pcc, 7)
    pause()
    sample()
    a.movep_imm(scr, 0x102)
    sample()
    pause()
    sample()
    a.movep_imm(pcc, 0)  # reset individuel avant l'essai de l'émetteur
    a.movep_imm(sccr, 0x8000)
    a.movep_imm(scr, 0x202)
    a.movep_imm(pcc, 7)
    a.movep_imm(stx, 0x55)
    pause()
    sample()
    a.movep_imm(sccr, 0)
    pause()
    sample()
    a.movep_imm(stxa, 0xA5)
    a.movei(a.X0, 0x3C)
    sample(stxa)
    a.movep_imm(pcc, 0)
    a.jmp(a.here())
    assert len(a.w) <= 512
    return b"".join(word.to_bytes(3, "big") for word in a.w)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Boot a temporary copy under TOS 4.04")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--sdma", action="store_true", help="Read even SDMA bytes without touching the DSP")
    mode.add_argument("--host", action="store_true", help="Also test host TX, INIT and DMA status")
    args = parser.parse_args()
    name = "SDMAPR" if args.sdma else "HIPROBE" if args.host else "SCIPROBE"
    defines = ["--defsym", "HOST_TEST=1"] if args.host else []
    output = ROOT / "tests/out/falcon_sci"
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        source = "falcon_sdma_probe.s" if args.sdma else "falcon_sci_probe.s"
        if not args.sdma:
            (work / "sci.bin").write_bytes(program())
        subprocess.run(["m68k-elf-as", "-m68000", *defines, ROOT / "tools" / source, "-o", "sci.o"],
                       cwd=work, check=True)
        if b"R_68K_" in subprocess.check_output(["m68k-elf-objdump", "-r", "sci.o"], cwd=work):
            raise RuntimeError("Probe must be position independent")
        subprocess.run(["m68k-elf-objcopy", "-O", "binary", "-j", ".text", "sci.o", "probe.bin"],
                       cwd=work, check=True)
        code = (work / "probe.bin").read_bytes()
        prg = struct.pack(">H6IH", 0x601A, len(code), 0, 0, 0, 0, 0, 0) + code + bytes(4)
        disk = build_floppy(prg, name)
        (output / f"{name}.PRG").write_bytes(prg)
        (output / f"{name}.ST").write_bytes(disk)
        print(output)
        if args.check:
            (work / "boot.st").write_bytes(disk)
            subprocess.run([HEADLESS, ROOT / "roms/tos404.img", "--machine", "falcon", "--mem", "4m",
                            "--disk", "boot.st", "--disk-ro", "--frames", "2101", "--dump-at", "2100",
                            "0", "4194304", "ram"], cwd=work, check=True, timeout=180)
            data = (work / "ram").read_bytes()
            # Signature de NeoST seulement. Toute mesure matérielle est à consigner séparément.
            if args.sdma:
                report = (b"02 04 06 08 0A 0C 0E 10 12\r\n00 00 00 00 00 00 00 00 00\r\n"
                          b"W08 L08 L0A (read at FF8908)\r\n00 00 00\r\n")
                if report not in data:
                    raise RuntimeError("Unexpected SDMA report")
                print(f"PASS Falcon {name}")
                return
            marker = b"ext/int, STXA\r\n"
            reports = [part[:17] for part in data.split(marker)[1:]]
            if b"03 0B 0B 00 03 00" not in reports:
                raise RuntimeError(f"Unexpected probe reports: {reports}")
            if args.host:
                host = [part[:26] for part in data.split(b"HM1/2/3 end\r\n")[1:]]
                if b"06 02 00 00 86 46 46 46 06" not in host:
                    raise RuntimeError(f"Unexpected host reports: {host}")
            print(f"PASS Falcon {name}")


if __name__ == "__main__":
    main()
