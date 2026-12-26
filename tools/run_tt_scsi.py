#!/usr/bin/env python3
"""Cartouche de diagnostic 68030, SCSI TT par MMIO, preuve fonctionnelle invité."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from make_hd_image import root_sector
from timing_extended import Assembler

ROOT = Path(__file__).resolve().parent.parent
NCR, DMA, MFP = 0x8781, 0x8701, 0xFA81
MARKER, BUFFER, FAST_BUFFER = 0x1000, 0x10000, 0x01000100
GOOD, BAD = 0x53435349, 0xBAD00000  # SCSI / étape de diagnostic


def cart():
    a = Assembler()

    def ncr(reg, value):
        a.byte(NCR + reg * 2, value)

    def check_byte(address, value):
        a.w(0x0C38, value, address)   # CMPI.B #value,xxx.W
        a.branch(0x6600, "halt")

    def check_long(address, value):
        a.w(0x0CB9); a.long(value); a.long(address)
        a.branch(0x6600, "halt")

    def swizzle(addr, value):
        for i, byte in enumerate(struct.pack(">I", value)):
            a.byte(addr + i * 2, byte)

    def command(cdb):
        ncr(0, 0x81); ncr(1, 5)       # sélection sans arbitrage, initiateur 7 + cible 0
        check_byte(NCR + 8, 0x43)     # BSY|SEL|DBP : parité impaire de $81
        ncr(1, 1)
        ncr(3, 2)
        for byte in cdb:
            ncr(0, byte)
            ncr(1, 0x11)
            ncr(1, 1)

    def gpip5(high):
        a.w(0x0838, 5, MFP)           # BTST #5,GPIP du MFP2 (actif bas)
        a.branch(0x6700 if high else 0x6600, "halt")

    def dma(pointer, count, to_disk, fault=None):
        ncr(1, int(to_disk))
        ncr(3, int(not to_disk))
        a.byte(DMA + 20, int(to_disk))
        swizzle(DMA, fault if fault is not None else pointer)
        swizzle(DMA + 8, count)
        ncr(2, 0x0A)                  # DMA + IRQ EOP
        ncr(5 if to_disk else 7, 0)
        if fault is not None:
            # [B] Manuel TT § II.6.1 et § V : erreur de bus, DMA coupé, b effacé à la lecture.
            a.byte(DMA + 20, 2 | int(to_disk))
            gpip5(False)
            check_byte(DMA + 20, 0x80 | int(to_disk))
            check_byte(DMA + 20, int(to_disk))
            gpip5(True)
            check_byte(MFP + 12, 0x80)    # IPR B : GPIP5 est bien descendu
            a.byte(MFP + 12, 0)
            swizzle(DMA, pointer)
        a.byte(DMA + 20, 2 | int(to_disk))
        # [B] Fin de compte : z posé, DMA coupé, z effacé par la lecture, GPIP5 relâché.
        check_byte(DMA + 20, 0x40 | int(to_disk))
        check_byte(DMA + 20, int(to_disk))
        gpip5(True)
        check_byte(DMA + 14, 0)
        check_byte(DMA + 6, (pointer + count) & 255)
        check_byte(NCR + 10, 0x90)   # EOP et IRQ du NCR
        check_byte(MFP + 10, 0x80)    # IPR A : GPIP7
        check_byte(MFP + 12, 0x80)    # IPR B : GPIP5
        a.w(0x1038, NCR + 14)        # lecture RPI, acquitte l'IRQ NCR
        check_byte(NCR + 10, 0x80)   # EOP persiste après lecture RPI
        ncr(2, 0)
        a.byte(DMA + 20, 0)          # acquitte DMAC
        a.byte(MFP + 10, 0); a.byte(MFP + 12, 0)

    def finish():
        ncr(3, 3)
        check_byte(NCR + 8, 0x6D)     # phase STATUS, REQ, DBP (octet 0 : parité impaire à 1)
        check_byte(NCR, 0)
        ncr(1, 0x10); ncr(1, 0)
        ncr(3, 7)
        check_byte(NCR + 8, 0x7D)     # MESSAGE IN, REQ, DBP
        check_byte(NCR, 0)
        ncr(1, 0x10); ncr(1, 0)
        check_byte(NCR + 8, 0)

    a.w(0x46FC, 0x2700)
    a.address(MARKER, BAD | 1)
    ncr(1, 0x80); ncr(1, 0)          # SCSI RESET
    a.w(0x1038, NCR + 14)
    a.byte(MFP + 2, 0x80)           # GPIP7 montant, GPIP5 descendant
    a.byte(MFP + 6, 0x80); a.byte(MFP + 8, 0x80)

    command((0x12, 0, 0, 0, 35, 0))
    dma(BUFFER, 35, False)
    check_long(BUFFER, 0x00000100)
    check_long(BUFFER + 8, 0x4E656F53)  # « NeoS », réponse INQUIRY
    check_byte(DMA + 15, ord("0"))
    check_byte(DMA + 16, ord("1"))
    check_byte(DMA + 17, ord("8"))
    a.w(0x4A39); a.long(BUFFER + 32)    # octet de fin conservé dans le DMAC
    a.branch(0x6600, "halt")
    finish()

    a.address(MARKER, BAD | 2)
    command((8, 0, 0, 1, 1, 0))         # READ(6), LBA 1
    dma(FAST_BUFFER, 512, False, fault=0x00C00000)  # erreur de bus puis reprise
    check_long(FAST_BUFFER, 0x54415441)
    check_long(FAST_BUFFER + 508, 0x54415441)
    finish()

    a.address(MARKER, BAD | 3)
    a.w(0x207C); a.long(FAST_BUFFER)
    a.w(0x20BC); a.long(0x4E454F53)
    command((0x2A, 0, 0, 0, 0, 2, 0, 0, 1, 0))  # WRITE(10), LBA 2
    dma(FAST_BUFFER, 512, True)
    finish()
    a.address(MARKER, BAD | 4)
    command((0x2A, 0, 0, 0, 0, 1, 0, 0, 0, 0))  # zéro bloc, aucune phase DMA
    finish()
    a.address(MARKER, BAD | 5)
    command((0x1B, 0, 0, 0, 1, 0))      # START STOP UNIT : GOOD sur SCSI (SCSI-2 § 9.2.17)
    finish()
    command((0x2F, 0, 0, 0, 0, 1, 0, 0, 1, 0))  # VERIFY(10) sans comparaison (§ 9.2.19)
    finish()
    a.address(MARKER, GOOD)
    a.label("halt"); a.w(0x4E72, 0x2700); a.branch(0x6000, "halt")
    return a.finish()[0]


def native_boot(base, td):
    # Secteur AHDI amorçable : le TOS doit lire le LBA 0 et exécuter le code
    # sans cartouche ni disquette. Le secteur retourne ensuite au firmware.
    image, marker, state = (td / name for name in ("boot.raw", "boot.bin", "boot.state"))
    code = struct.pack(">HIHH", 0x21FC, 0x54545343, MARKER, 0x4E75)
    image.write_bytes(root_sector(2048, 1, 2047, code) + bytes(2047 * 512))
    # Les deux clés de neost.cfg doivent conserver leurs bus respectifs.
    acsi = td / "acsi.raw"
    acsi.write_bytes(bytes(512 * 4))
    cfg = td / "neost.cfg"
    cfg.write_text(f"acsi={acsi.name}\nscsi={image.name}\n", encoding="utf-8")
    command = [*base, "--from-cfg", cfg]
    subprocess.run([*command, "--frames", "1200", "--key-hold", "5", "--scancode-at", "800", "39",
                    "--dump-at", "1199", f"{MARKER:x}", "4", marker, "--save-state", state],
                   check=True, timeout=120)
    if marker.read_bytes() != b"TTSC":
        raise SystemExit("TT SCSI boot sector was not executed by TOS")
    print("TT SCSI PASS: TOS executed the SCSI root sector", flush=True)

    # Même secteur sur la cible 3 (clé scsi3 de neost.cfg), cible 0 sans pilote :
    # TOS 3.06 parcourt les ID et amorce la cible 3. L'ID 7 du TT est refusé.
    blank = td / "blank.raw"
    blank.write_bytes(bytes(16 * 512))
    cfg3 = td / "neost3.cfg"
    cfg3.write_text(f"scsi={blank.name}\nscsi3={image.name}\n", encoding="utf-8")
    marker.unlink()
    subprocess.run([*base, "--from-cfg", cfg3, "--frames", "1200", "--key-hold", "5", "--scancode-at", "800", "39",
                    "--dump-at", "1199", f"{MARKER:x}", "4", marker], check=True, timeout=120)
    if marker.read_bytes() != b"TTSC":
        raise SystemExit("TT SCSI boot sector on target 3 was not executed by TOS")
    refused = subprocess.run([*base, "--scsi", f"7:{image}", "--frames", "1"], capture_output=True, text=True, timeout=30)
    if refused.returncode == 0 or "7 is the TT initiator" not in refused.stderr:
        raise SystemExit("TT SCSI target 7 should be refused")
    print("TT SCSI PASS: TOS booted from target 3 (scsi3 key); target 7 refused", flush=True)

    restore = [*command, "--frames", "1", "--load-state", state]
    subprocess.run(restore, check=True, timeout=30)
    st = image.stat()
    with image.open("r+b") as disk:
        disk.seek(-1, os.SEEK_END)
        disk.write(bytes([0xA5]))
    os.utime(image, ns=(st.st_atime_ns, st.st_mtime_ns + 2_000_000_000))
    result = subprocess.run(restore, capture_output=True, text=True, timeout=30)
    if result.returncode == 0 or "TT SCSI media" not in result.stderr:
        raise SystemExit(f"TT SCSI modified image should invalidate the saved state\n{result.stderr}")
    print("TT SCSI PASS: state reload and rejection after image modification", flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--binary", type=Path, default=ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless"))
    p.add_argument("--rom", type=Path, default=ROOT / "roms/tos306uk.img")
    args = p.parse_args()
    if not args.rom.is_file():
        print(f"TT SCSI SKIP: {args.rom} missing")
        return 77
    base = [args.binary.resolve(), args.rom.resolve(), "--machine", "tt", "--mem", "2m",
            "--tt-ram", "4m", "--no-disk"]
    with tempfile.TemporaryDirectory(prefix="neost-tt-scsi-") as td:
        td = Path(td)
        image, program, marker = (td / name for name in ("scsi.raw", "probe.bin", "marker.bin"))
        image.write_bytes(bytes(512) + b"TATA" * 128 + bytes(512))
        program.write_bytes(cart())
        subprocess.run([*base, "--scsi", image, "--cart", program, "--frames", "8",
                        "--dump-at", "7", f"{MARKER:x}", "4", marker], check=True, timeout=60)
        actual = int.from_bytes(marker.read_bytes(), "big")
        if actual != GOOD:
            raise SystemExit(f"TT SCSI guest did not finish: marker 0x{actual:08X}")
        if image.read_bytes() != bytes(512) + b"TATA" * 128 + b"NEOS" + b"TATA" * 127:
            raise SystemExit("TT SCSI WRITE(10) sector verification failed")
        print("TT SCSI PASS: INQUIRY, READ(6), WRITE(10), IRQ NCR + DMAC, DMA to TT-RAM, "
              "DMAC status cleared on read and DMA disabled on bus error and terminal count, "
              "START STOP UNIT and VERIFY", flush=True)
        native_boot(base, td)
    return 0


if __name__ == "__main__":
    sys.exit(main())
