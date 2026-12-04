#!/usr/bin/env python3
"""Ports série du TT : Serial 1 (USART du MFP2) et canal A du SCC sur Serial 2 ou LAN."""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile

from timing_extended import Assembler
from run_tt_probes import write_boot_rom

ROOT = Path(__file__).resolve().parent.parent
MFP2 = 0xFA81                     # GPIP du second MFP ; registres impairs à +2
SCC_CONTROL, SCC_DATA, MARKER = 0x8C81, 0x8C83, 0x1000
SERIAL1, SERIAL2, LAN = b"S1!", b"AB", b"XY"


def program():
    a = Assembler()

    def scc(reg, value):
        a.byte(SCC_CONTROL, reg)
        a.byte(SCC_CONTROL, value)

    def psg_bit(reg, mask, high):
        a.byte(0x8800, reg)
        a.w(0x1038, 0x8800)           # MOVE.B registre PSG,D0
        a.w(0x0000 if high else 0x0200, mask if high else 0xFF ^ mask)  # ORI.B / ANDI.B
        a.w(0x11C0, 0x8802)           # MOVE.B D0,PSG data

    def scc_send(tag, payload):
        for i, byte in enumerate(payload):
            a.label(f"{tag}{i}")
            a.w(0x0838, 2, SCC_CONTROL)   # BTST #2,RR0 : tampon d'émission vide
            a.branch(0x6700, f"{tag}{i}")
            a.byte(SCC_DATA, byte)
        a.label(f"{tag}_sent")
        a.byte(SCC_CONTROL, 1)            # RR1
        a.w(0x0838, 0, SCC_CONTROL)       # BTST #0 : All Sent
        a.branch(0x6700, f"{tag}_sent")

    a.w(0x46FC, 0x2700)
    # [B] MC68901 § 6 : Timer D /4, compte 1, horloge USART /16, 8 bits, un stop.
    a.byte(MFP2 + 0x1C, 0x01)             # TCDCR ($FFFA9D)
    a.byte(MFP2 + 0x24, 0x01)             # TDDR ($FFFAA5)
    a.byte(MFP2 + 0x28, 0x88)             # UCR ($FFFAA9)
    a.byte(MFP2 + 0x2C, 0x01)             # TSR ($FFFAAD) : émetteur actif
    for i, byte in enumerate(SERIAL1):
        a.label(f"mfp{i}")
        a.w(0x0838, 7, MFP2 + 0x2C)       # BTST #7,TSR : tampon vide
        a.branch(0x6700, f"mfp{i}")
        a.byte(MFP2 + 0x2E, byte)         # UDR ($FFFAAF)
    a.label("mfp_done")
    a.w(0x0838, 7, MFP2 + 0x2C)
    a.branch(0x6700, "mfp_done")
    # [B] Zilog UM010902-0609 : asynchrone x16, 8 bits, BRG sur PCLK.
    for reg, value in [(9, 0x80), (4, 0x44), (3, 0xC0), (5, 0x68), (11, 0x50),
                       (12, 6), (13, 0), (14, 0x02), (14, 0x03), (3, 0xC1), (5, 0x68)]:
        scc(reg, value)
    psg_bit(7, 0x40, True)                # port A du PSG en sortie
    psg_bit(14, 0x80, True)               # PA7 haut : canal A sur Serial 2
    scc_send("ser2_", SERIAL2)
    psg_bit(14, 0x80, False)              # PA7 bas : canal A sur la prise LAN
    scc_send("lan_", LAN)
    a.address(MARKER, 0x53455231)         # « SER1 »
    a.label("done"); a.w(0x4E72, 0x2700); a.branch(0x6000, "done")
    return a.finish()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--binary", type=Path, default=ROOT / "build" /
                   ("neost-headless.exe" if sys.platform == "win32" else "neost-headless"))
    args = p.parse_args()
    with tempfile.TemporaryDirectory(prefix="neost-tt-serial-") as tmp:
        d = Path(tmp)
        rom, cart, marker = d / "boot.img", d / "cart.bin", d / "marker.bin"
        write_boot_rom(rom)
        cart.write_bytes(program()[0])
        s1, sa, sb = d / "serial1.bin", d / "scc_a.bin", d / "scc_b.bin"
        result = subprocess.run([args.binary.resolve(), rom, "--machine", "tt", "--mem", "2m", "--no-disk",
                                 "--cart", cart, "--frames", "40", "--dump-at", "39", f"{MARKER:x}", "4", marker,
                                 "--serial1-dump", s1, "--scc-a-dump", sa, "--scc-dump", sb],
                                capture_output=True, text=True, timeout=60)
        log = result.stdout + result.stderr
        if result.returncode or marker.read_bytes() != b"SER1":
            raise SystemExit(f"TT serial FAIL: guest did not finish\n{log[-3000:]}")
        got = (s1.read_bytes(), sa.read_bytes(), sb.read_bytes())
        if got != (SERIAL1, SERIAL2, b""):
            raise SystemExit(f"TT serial FAIL: Serial 1 {got[0]!r}, Serial 2 {got[1]!r}, Modem 2 {got[2]!r}")
    print("TT serial PASS: Serial 1 (MFP2 USART), Serial 2 with PA7 high, nothing captured with PA7 low")
    return 0


if __name__ == "__main__":
    sys.exit(main())
