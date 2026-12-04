#!/usr/bin/env python3
"""SCSI du Falcon030 : le 53C80 derrière le DMA ST (mode HDC de $FF8604/06).

Juges, sur des images générées ici (aucun outil externe) :
  1. cartouche de diagnostic : le 68030 parle au 5380 par $FF8606/$FF8604 en mots, comme
     le pilote EmuTOS (bios/scsi.c) : sélection de la cible 0, READ(6) d'un bloc par le DMA
     du disque, IRQ de fin de phase sur GPIP5, STATUS et MESSAGE IN en PIO, puis sélection
     d'une cible absente (BSY jamais rendu) ;
  2. TOS 4.04 (privé, facultatif) : exécute-t-il le secteur racine d'un disque SCSI ?
  3. EmuTOS 512k (libre) monte la partition FAT16 de la cible 0 en C: et y lance
     AUTO\\FSCSI.PRG.

L'image est dans l'ordre logique (le bus SCSI transporte des octets : rien à retourner,
contrairement à l'IDE, cf. run_falcon_ide.py).
"""
import argparse
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from make_hd_image import part_type, root_sector
from run_falcon_ide import fat16_volume, probed
from run_libretro import write_prg
from timing_extended import Assembler

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
MARKER = 0x200000            # témoins en RAM (4 Mio) : sonde, secteur racine, AUTO
BUFFER = 0x100000            # tampon DMA de la sonde, en ST-RAM
GOOD, BAD = 0x46534353, 0xBAD00000   # « FSCS »


def scsi_disk(files: dict, boot_code: bytes = b"", part_sectors: int = 16384) -> bytes:
    """Disque Atari (secteur racine AHDI, une partition GEM FAT16 au secteur 2)."""
    assert part_type(part_sectors) == b"GEM"
    total = 2 + part_sectors
    return root_sector(total, 2, part_sectors, boot_code) + bytes(512) + fat16_volume(part_sectors, files)


def probe_cart() -> bytes:
    """Cartouche de diagnostic : registres du 5380 par le DMA ST, adresses courtes."""
    a = Assembler()

    def mark(step):
        a.w(0x23FC); a.long(BAD | step); a.long(MARKER)       # MOVE.L #,abs.L

    def put(reg, value):
        a.w(0x31FC, 0x88 | reg, 0x8606)                      # MOVE.W #$88+reg,$FFFF8606.W
        a.w(0x31FC, value & 0xFF, 0x8604)                    # MOVE.W #v,$FFFF8604.W

    def ctl(value):
        a.w(0x31FC, value, 0x8606)

    def get(reg):
        a.w(0x31FC, 0x88 | reg, 0x8606)
        a.w(0x3038, 0x8604)                                  # MOVE.W $FFFF8604.W,D0

    def expect(mask, value):
        a.w(0x0240, mask)                                    # ANDI.W #mask,D0
        a.w(0x0C40, value); a.branch(0x6600, "halt")         # CMPI.W #v,D0 ; BNE halt

    def gpip5(low):
        a.w(0x0838, 5, 0xFA01)                               # BTST #5,$FFFFFA01.W
        a.branch(0x6600 if low else 0x6700, "halt")

    def wait_gpip5_low():
        top = f"irq{len(a.code)}"
        a.label(top)
        a.w(0x0838, 5, 0xFA01)
        a.branch(0x6600, top)

    a.w(0x46FC, 0x2700)                                      # MOVE #$2700,SR
    mark(1)
    # Sélection de la cible 0 par l'initiateur 7, sans arbitrage ni ATN.
    put(3, 0); put(4, 0); put(2, 0)
    put(0, 0x81); put(1, 0x05)
    get(4); expect(0x42, 0x42)                               # BSY|SEL
    put(1, 0x01)                                             # SEL relâché
    get(4); expect(0x1C, 0x08)                               # phase COMMAND (C/D)
    mark(2)
    put(3, 2)
    for byte in (0x08, 0x00, 0x00, 0x01, 0x01, 0x00):         # READ(6) LBA 1, un bloc
        put(0, byte); put(1, 0x11); put(1, 0x01)
    put(1, 0)
    get(4); expect(0x1C, 0x04)                               # phase DATA IN (I/O)
    put(3, 1)
    mark(3)
    # setup_falcon_dma d'EmuTOS : mode DMA, adresse, bascule du sens, compteur.
    put(2, 0x02)
    for off, shift in ((0x8609, 16), (0x860B, 8), (0x860D, 0)):
        a.w(0x11FC, (BUFFER >> shift) & 0xFF, off)           # MOVE.B #,$FFFF86xx.W
    ctl(0x0190); ctl(0x0090)
    a.w(0x31FC, 1, 0x8604)                                   # un secteur
    put(7, 0)                                                # Start DMA Initiator Receive
    ctl(0x0000)                                              # le SDMA sert le DRQ
    wait_gpip5_low()                                         # fin de DATA IN : non-concordance
    mark(4)
    a.w(0x0CB9); a.long(0x4C424131); a.long(BUFFER)          # CMPI.L #'LBA1',BUFFER
    a.branch(0x6600, "halt")
    a.w(0x1038, 0x860D)                                      # MOVE.B $FFFF860D.W,D0
    a.w(0x0C00, 0x0000); a.branch(0x6600, "halt")            # adresse de fin $100200 : octet bas 0
    a.w(0x1038, 0x860B)
    a.w(0x0C00, 0x0002); a.branch(0x6600, "halt")
    get(5); expect(0x18, 0x10)                               # IRQ, phase non concordante
    get(7)                                                   # acquittement
    gpip5(False)
    mark(5)
    put(2, 0)
    put(3, 3); get(0); expect(0xFF, 0x00)                    # STATUS GOOD
    put(1, 0x10); put(1, 0)
    put(3, 7); get(0); expect(0xFF, 0x00)                    # COMMAND COMPLETE
    put(1, 0x10); put(1, 0)
    get(4); expect(0x40, 0x00)                               # bus libre
    mark(6)
    # Cible 3 absente : personne ne rend BSY.
    put(0, 0x88); put(1, 0x05)
    get(4); expect(0x40, 0x00)
    put(1, 0)
    gpip5(False)
    ctl(0x0080)
    a.w(0x23FC); a.long(GOOD); a.long(MARKER)
    a.label("halt"); a.w(0x4E72, 0x2700); a.branch(0x6000, "halt")
    return a.finish()[0]


def run(cmd, timeout=300):
    return subprocess.run([str(c) for c in cmd], capture_output=True, text=True, timeout=timeout)


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--binary", type=Path, default=HEADLESS)
    p.add_argument("--tos", type=Path, default=ROOT / "roms" / "tos404.img")
    p.add_argument("--emutos", type=Path, default=ROOT / "roms" / "etos512us.img")
    args = p.parse_args()
    if not args.binary.is_file():
        print(f"Build required: {args.binary}", file=sys.stderr)
        return 2
    roms = [r for r in (args.tos, args.emutos) if r.is_file()]
    if not roms:
        print("FALCON SCSI SKIP: neither TOS 4.04 nor EmuTOS 512k present")
        return 77
    failures = 0
    with tempfile.TemporaryDirectory(prefix="neost-falcon-scsi-") as work:
        d = Path(work)
        base = lambda rom: [args.binary, rom, "--machine", "falcon", "--mem", "4m", "--no-disk"]

        # 1. Sonde 68030 par cartouche.
        disk = d / "probe.raw"
        sectors = bytearray(64 * 512)
        sectors[512:516] = b"LBA1"
        disk.write_bytes(bytes(sectors))
        cart = d / "probe.cart"
        cart.write_bytes(probe_cart())
        r = run([*base(roms[0]), "--scsi", disk, "--cart", cart, "--frames", "20",
                 "--probe", f"scsi={MARKER:x}:4", "--probe-every", "19"])
        got = probed(r.stdout + r.stderr, "scsi")
        if r.returncode or got != GOOD:
            print(f"FALCON SCSI FAIL: 68030 probe marker {got if got is None else hex(got)}\n"
                  f"{r.stderr[-2000:]}", file=sys.stderr)
            failures += 1
        else:
            print("FALCON SCSI PASS: 68030 probe — 5380 registers through $FF8606/$FF8604, "
                  "selection, READ(6) by the disk DMA, phase-mismatch IRQ on GPIP5, status "
                  "and message by PIO, absent target never answers BSY", flush=True)

        prg = d / "FSCSI.PRG"
        write_prg(prg, [0x23FC, GOOD >> 16, GOOD & 0xFFFF, MARKER >> 16, MARKER & 0xFFFF, 0x4267, 0x4E41])
        files = {"AUTO/FSCSI.PRG": prg.read_bytes()}

        # 2. TOS 4.04 : secteur racine amorçable (MOVE.L #'ROOT',MARKER+4 ; RTS).
        if args.tos.is_file():
            boot = struct.pack(">HIIH", 0x23FC, 0x524F4F54, MARKER + 4, 0x4E75)
            disk = d / "tos.raw"
            disk.write_bytes(scsi_disk(files, boot))
            r = run([*base(args.tos), "--scsi", disk, "--frames", "1500",
                     "--probe", f"root={MARKER + 4:x}:4", "--probe-every", "100"])
            got = probed(r.stdout + r.stderr, "root")
            if r.returncode or got != 0x524F4F54:
                print(f"FALCON SCSI FAIL: TOS 4.04 did not execute the SCSI root sector "
                      f"(marker {got if got is None else hex(got)})\n{r.stderr[-2000:]}", file=sys.stderr)
                failures += 1
            else:
                print("FALCON SCSI PASS: TOS 4.04 executed the bootable SCSI root sector", flush=True)
        else:
            print(f"FALCON SCSI SKIP: {args.tos.name} missing (TOS boot sector case)")

        # 3. EmuTOS 512k : C: sur la partition FAT16, AUTO\FSCSI.PRG.
        if args.emutos.is_file():
            disk = d / "emutos.raw"
            disk.write_bytes(scsi_disk(files))
            r = run([*base(args.emutos), "--scsi", disk, "--frames", "1500",
                     "--probe", f"auto={MARKER:x}:4", "--probe-every", "100",
                     "--probe", "drvbits=4c2:4"])
            out = r.stdout + r.stderr
            got, drv = probed(out, "auto"), probed(out, "drvbits")
            if r.returncode or got != GOOD or not drv or not (drv & 4):
                print(f"FALCON SCSI FAIL: EmuTOS AUTO marker {got if got is None else hex(got)}, "
                      f"_drvbits {drv if drv is None else hex(drv)}\n{r.stderr[-2000:]}", file=sys.stderr)
                failures += 1
            else:
                print(f"FALCON SCSI PASS: EmuTOS 512k mounted C: from SCSI target 0 "
                      f"(_drvbits ${drv:08X}) and ran C:\\AUTO\\FSCSI.PRG", flush=True)
        else:
            print(f"FALCON SCSI SKIP: {args.emutos.name} missing (EmuTOS case)")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
