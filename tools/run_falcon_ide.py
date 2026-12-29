#!/usr/bin/env python3
"""Port IDE du Falcon030 : sonde 68030 par MMIO, amorçage TOS 4 et C: sous EmuTOS 512k.

Trois juges, sur des images générées ici (aucun outil externe) :
  1. cartouche de diagnostic : le 68030 relâche RESET- par le PSG (IOA7), lit IDENTIFY
     en mots et en longs, attend l'IRQ sur GPIP5 du MFP, écrit puis relit un secteur ;
  2. TOS 4.04 (privé, facultatif) exécute le secteur racine amorçable du maître IDE ;
  3. EmuTOS 512k (libre) monte les volumes FAT16 (AHDI et MBR) en C: et y lance AUTO\\FIDE.PRG.

L'image AHDI est le support PHYSIQUE (ordre ATA, octet pair sur DD7-0) : le volume, construit
dans l'ordre où le 68030 le voit, est retourné par paires d'octets avant d'être écrit,
comme le serait un disque formaté par un Falcon (cf. src/io/FalconIde.hpp).
"""
import argparse
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from make_hd_image import part_type, root_sector
from run_libretro import write_prg
from timing_extended import Assembler

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
MARKER = 0x200000            # témoins en RAM (4 Mio) : sonde, secteur racine, AUTO
GOOD, BAD = 0x46494445, 0xBAD00000   # « FIDE »


def swap_pairs(data: bytes) -> bytes:
    """Ordre 68030 → ordre du disque : DD15-8 porte l'octet pair vu du CPU."""
    out = bytearray(len(data))
    out[0::2] = data[1::2]
    out[1::2] = data[0::2]
    return bytes(out)


def fat16_volume(sectors: int, files: dict) -> bytes:
    """Volume FAT16 (512 o/secteur, 2 secteurs/cluster, 512 entrées racine), un niveau de
    dossiers. BPB et FAT petit-boutistes, comme tout FAT, Atari compris."""
    spc, nroot, res = 2, 512, 1
    clusters = sectors // spc
    fat_sectors = (2 * (clusters + 2) + 511) // 512
    root = (res + 2 * fat_sectors) * 512
    data = root + nroot * 32
    assert (sectors - data // 512) // spc > 4084, "FAT16 demande plus de 4084 clusters"
    img = bytearray(sectors * 512)
    img[0:2] = b"\x60\x38"
    img[2:8] = b"NEOST "
    struct.pack_into("<HBHBHHBHHHI", img, 0x0B, 512, spc, res, 2, nroot,
                     sectors if sectors < 65536 else 0, 0xF8, fat_sectors, 32, 2, 0)
    cluster_bytes = spc * 512

    def fat(idx, val):
        for base in (res * 512, (res + fat_sectors) * 512):
            struct.pack_into("<H", img, base + 2 * idx, val)
    fat(0, 0xFFF8)
    fat(1, 0xFFFF)
    state = {"cluster": 2}

    def entry(at, name, attr, cluster, size):
        base, _, ext = name.partition(".")
        img[at:at + 11] = (base.ljust(8) + ext.ljust(3)).encode()
        img[at + 11] = attr
        struct.pack_into("<HI", img, at + 26, cluster, size)

    def alloc(content):
        c = state["cluster"]
        n = max(1, (len(content) + cluster_bytes - 1) // cluster_bytes)
        off = data + (c - 2) * cluster_bytes
        img[off:off + len(content)] = content
        for k in range(n):
            fat(c + k, c + k + 1 if k + 1 < n else 0xFFFF)
        state["cluster"] += n
        return c

    dirs, slot = {}, 0
    for path, content in files.items():
        folder, _, name = path.rpartition("/")
        if folder and folder not in dirs:
            c = alloc(bytes(cluster_bytes))
            entry(root + slot * 32, folder, 0x10, c, 0)
            slot += 1
            d = data + (c - 2) * cluster_bytes
            entry(d, ".", 0x10, c, 0)
            entry(d + 32, "..", 0x10, 0, 0)
            img[d:d + 11] = b".          "
            img[d + 32:d + 43] = b"..         "
            dirs[folder] = [d, 2]
        c = alloc(content)
        if folder:
            d, n = dirs[folder]
            entry(d + n * 32, name, 0x20, c, len(content))
            dirs[folder][1] += 1
        else:
            entry(root + slot * 32, name, 0x20, c, len(content))
            slot += 1
    return bytes(img)


def ide_disk(files: dict, boot_code: bytes = b"", part_sectors: int = 16384) -> bytes:
    """Disque Atari (secteur racine AHDI, une partition GEM FAT16 au secteur 2), retourné
    pour le support IDE. `boot_code` rend le secteur racine amorçable (somme $1234)."""
    assert part_type(part_sectors) == b"GEM"
    total = 2 + part_sectors
    logical = root_sector(total, 2, part_sectors, boot_code) + bytes(512) + fat16_volume(part_sectors, files)
    return swap_pairs(logical)


def mbr_disk(files: dict) -> bytes:
    """Une partition DOS FAT16 de type 04h au LBA 63, sans pilote Atari."""
    start, sectors = 63, 16384
    disk = bytearray(start * 512)
    struct.pack_into("<B3sB3sII", disk, 446, 0x80, bytes((1, 1, 0)), 4,
                     bytes((254, 255, 255)), start, sectors)
    volume = bytearray(fat16_volume(sectors, files))
    struct.pack_into("<I", volume, 28, start)  # secteurs cachés du BPB
    disk[510:512] = volume[510:512] = bytes((0x55, 0xAA))
    return bytes(disk + volume)


def probe_cart(sectors: int) -> bytes:
    """Cartouche de diagnostic : registres IDE par A0 = $FFF00000 (adresses longues)."""
    a = Assembler()

    def mark(step):
        a.w(0x23FC); a.long(BAD | step); a.long(MARKER)       # MOVE.L #,abs.L

    def check_reg(disp, value):
        a.w(0x0C28, value & 0xFF, disp)                      # CMPI.B #v,d16(A0)
        a.branch(0x6600, "halt")

    def put(disp, value):
        a.w(0x117C, value & 0xFF, disp)                      # MOVE.B #v,d16(A0)

    def wait_not_busy():
        top = f"busy{len(a.code)}"
        a.label(top)
        a.w(0x0828, 7, 0x39)                                 # BTST #7,$39(A0) : Alt Status
        a.branch(0x6600, top)

    def gpip5(low):
        a.w(0x0838, 5, 0xFA01)                               # BTST #5,$FFFFFA01.W
        a.branch(0x6600 if low else 0x6700, "halt")

    a.w(0x46FC, 0x2700)                                      # MOVE #$2700,SR
    a.w(0x41F9); a.long(0xFFF00000)                          # LEA $FFF00000,A0
    mark(1)
    # [B] Schéma rév. A feuille 2 : IOA7 → RESET- ; port A en sortie (R7 bit 6), IOA7 = 0.
    a.byte(0x8800, 7); a.byte(0x8802, 0xC0)
    a.byte(0x8800, 14); a.byte(0x8802, 0x07)
    wait_not_busy()
    mark(2)
    check_reg(0x1D, 0x50)                                    # DRDY|DSC
    check_reg(0x09, 0x01); check_reg(0x0D, 0x01)             # signature
    check_reg(0x05, 0x01)                                    # diagnostic 01h
    # IDENTIFY : INTRQ → GPIP5 bas (ET câblé avec le FDC au repos), acquittée par Status.
    put(0x39, 0x00)                                          # nIEN = 0
    put(0x19, 0xA0); put(0x1D, 0xEC)
    wait_not_busy()
    mark(3)
    gpip5(True)
    check_reg(0x39, 0x58)                                    # Alt Status : INTRQ maintenue
    gpip5(True)
    check_reg(0x1D, 0x58)                                    # Status : INTRQ acquittée
    gpip5(False)
    mark(4)
    a.w(0x3010)                                              # MOVE.W (A0),D0 : mot 0
    a.w(0x0C40, 0x0040); a.branch(0x6600, "halt")            # CMPI.W #$0040,D0
    a.w(0x2010)                                              # MOVE.L (A0),D0 : mots 1-2
    cyls = min(16383, sectors // (16 * 63)) if sectors >= 16 * 63 else None
    if cyls is not None:
        a.w(0x0C80); a.long(cyls << 16); a.branch(0x6600, "halt")
    a.w(0x323C, 252)                                         # MOVE.W #252,D1
    a.label("skip"); a.w(0x3010); a.w(0x51C9);
    a.fixups.append((len(a.code), "skip", 2)); a.w(0)       # DBRA D1,skip
    check_reg(0x1D, 0x50)                                    # DRQ retombé, pas d'INTRQ
    gpip5(False)
    mark(5)
    # WRITE SECTORS LBA 3 : motif $C0DE + rang, en mots ; INTRQ de fin.
    put(0x19, 0xE0); put(0x15, 0); put(0x11, 0); put(0x0D, 3); put(0x09, 1); put(0x1D, 0x30)
    wait_not_busy()
    check_reg(0x1D, 0x58)
    gpip5(False)                                             # pas d'INTRQ au premier bloc
    a.w(0x323C, 255); a.w(0x303C, 0xC0DE)                    # D1 = 255, D0 = $C0DE
    a.label("wloop"); a.w(0x3080); a.w(0x5240); a.w(0x51C9)  # MOVE.W D0,(A0) ; ADDQ #1 ; DBRA
    a.fixups.append((len(a.code), "wloop", 2)); a.w(0)
    wait_not_busy()
    mark(6)
    gpip5(True)
    check_reg(0x1D, 0x50)
    # READ SECTORS LBA 3 en longs : $C0DE C0DF, … L'écriture a laissé l'adresse du dernier
    # secteur et un compte nul (256 secteurs) : on les recharge.
    put(0x0D, 3); put(0x09, 1); put(0x1D, 0x20)
    wait_not_busy()
    check_reg(0x1D, 0x58)
    a.w(0x2010)
    a.w(0x0C80); a.long(0xC0DEC0DF); a.branch(0x6600, "halt")
    a.w(0x323C, 126)
    a.label("rloop"); a.w(0x2010); a.w(0x51C9)
    a.fixups.append((len(a.code), "rloop", 2)); a.w(0)
    a.w(0x0C80); a.long(0xC1DCC1DD); a.branch(0x6600, "halt")   # dernier long : rangs 254-255
    check_reg(0x1D, 0x50)
    mark(7)
    # Esclave absent : Status 00h, registres du maître.
    put(0x19, 0xB0)
    check_reg(0x1D, 0x00)
    check_reg(0x0D, 0x03)                                    # Sector Number du maître
    put(0x19, 0xA0)
    a.w(0x23FC); a.long(GOOD); a.long(MARKER)
    a.label("halt"); a.w(0x4E72, 0x2700); a.branch(0x6000, "halt")
    return a.finish()[0]


def run(cmd, timeout=300):
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True, timeout=timeout)
    return r


def probed(out: str, name: str):
    """Dernière valeur rapportée par --probe NAME=… (hexadécimal), ou None."""
    value = None
    for line in out.splitlines():
        low = line.lower()
        key = f"{name}=0x"
        if key in low:
            value = int(low.split(key, 1)[1][:8], 16)
    return value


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
        print("FALCON IDE SKIP: neither TOS 4.04 nor EmuTOS 512k present")
        return 77
    failures = 0
    with tempfile.TemporaryDirectory(prefix="neost-falcon-ide-") as work:
        d = Path(work)
        base = lambda rom: [args.binary, rom, "--machine", "falcon", "--mem", "4m", "--no-disk"]

        # 1. Sonde 68030 par cartouche.
        disk = d / "probe.raw"
        disk.write_bytes(bytes(64 * 512))
        cart = d / "probe.cart"
        cart.write_bytes(probe_cart(64))
        # Le maître seul reste occupé 450 ms après RESET- (ATA-1 § 6.3.4) : 27 trames.
        r = run([*base(roms[0]), "--ide", disk, "--cart", cart, "--frames", "50",
                 "--probe", f"ide={MARKER:x}:4", "--probe-every", "49"])
        got = probed(r.stdout + r.stderr, "ide")
        sector = disk.read_bytes()[3 * 512:4 * 512]
        want = b"".join(struct.pack("<H", 0xC0DE + i) for i in range(256))
        if r.returncode or got != GOOD or sector != want:
            print(f"FALCON IDE FAIL: 68030 probe marker {got if got is None else hex(got)}, "
                  f"sector written {'ok' if sector == want else 'wrong'}\n{r.stderr[-2000:]}", file=sys.stderr)
            failures += 1
        else:
            print("FALCON IDE PASS: 68030 probe — PSG IOA7 releases RESET-, IDENTIFY by word and "
                  "long, INTRQ on GPIP5 cleared by Status, WRITE/READ SECTORS, sector stored in "
                  "ATA byte order, absent slave reads 00h", flush=True)

        prg = d / "FIDE.PRG"
        write_prg(prg, [0x23FC, GOOD >> 16, GOOD & 0xFFFF, MARKER >> 16, MARKER & 0xFFFF, 0x4267, 0x4E41])
        files = {"AUTO/FIDE.PRG": prg.read_bytes()}

        # 2. TOS 4.04 : secteur racine amorçable (MOVE.L #'ROOT',MARKER+4 ; RTS).
        if args.tos.is_file():
            boot = struct.pack(">HIIH", 0x23FC, 0x524F4F54, MARKER + 4, 0x4E75)
            disk = d / "tos.raw"
            disk.write_bytes(ide_disk(files, boot))
            r = run([*base(args.tos), "--ide", disk, "--frames", "1500",
                     "--probe", f"root={MARKER + 4:x}:4", "--probe-every", "100"])
            got = probed(r.stdout + r.stderr, "root")
            if r.returncode or got != 0x524F4F54:
                print(f"FALCON IDE FAIL: TOS 4.04 did not execute the IDE root sector "
                      f"(marker {got if got is None else hex(got)})\n{r.stderr[-2000:]}", file=sys.stderr)
                failures += 1
            else:
                print("FALCON IDE PASS: TOS 4.04 executed the bootable IDE root sector", flush=True)
            # Ordre imposé à contresens (--ide-order 0=cpu) sur ce disque dans l'ordre du
            # disque : TOS reçoit le secteur racine retourné, sa somme n'est plus $1234.
            # (EmuTOS, lui, reconnaît un câble croisé et monte C: dans les deux ordres.)
            r = run([*base(args.tos), "--ide", disk, "--ide-order", "0=cpu", "--frames", "1500",
                     "--probe", f"root={MARKER + 4:x}:4", "--probe-every", "100"])
            got = probed(r.stdout + r.stderr, "root")
            if r.returncode or got == 0x524F4F54 or "(forced)" not in r.stderr:
                print(f"FALCON IDE FAIL: --ide-order 0=cpu did not swap the drive-order image "
                      f"(marker {got if got is None else hex(got)})", file=sys.stderr)
                failures += 1
            else:
                print("FALCON IDE PASS: --ide-order 0=cpu forces the 68030 byte order: TOS 4.04 "
                      "no longer executes the swapped root sector", flush=True)
            # Même disque dans l'ordre du 68030 (non retourné). Sans détection, la somme $1234
            # lue par TOS changerait (câblage DD0-15 ↔ D0-15, jugé par le cas précédent) ;
            # l'identifiant AHDI lisible en $1C7 le fait reconnaître et retourner à l'accès.
            disk.write_bytes(swap_pairs(disk.read_bytes()))
            r = run([*base(args.tos), "--ide", disk, "--frames", "1500",
                     "--probe", f"root={MARKER + 4:x}:4", "--probe-every", "100"])
            got = probed(r.stdout + r.stderr, "root")
            if r.returncode or got != 0x524F4F54 or "68030 byte order" not in r.stderr:
                print("FALCON IDE FAIL: an image in 68030 byte order was not recognised by its "
                      f"AHDI table (marker {got if got is None else hex(got)})", file=sys.stderr)
                failures += 1
            else:
                print("FALCON IDE PASS: the same disk in 68030 byte order is recognised by its "
                      "AHDI table and boots", flush=True)
        else:
            print(f"FALCON IDE SKIP: {args.tos.name} missing (TOS boot sector case)")

        # 3. EmuTOS 512k : C: sur la partition FAT16, AUTO\FIDE.PRG.
        if args.emutos.is_file():
            disk = d / "emutos.raw"
            dos = mbr_disk(files)
            for label, image in (("AHDI", ide_disk(files)), ("MBR", dos),
                                 ("word-swapped MBR", swap_pairs(dos))):
                disk.write_bytes(image)
                r = run([*base(args.emutos), "--ide", disk, "--frames", "1500",
                         "--probe", f"auto={MARKER:x}:4", "--probe-every", "100",
                         "--probe", "drvbits=4c2:4"])
                out = r.stdout + r.stderr
                got, drv = probed(out, "auto"), probed(out, "drvbits")
                if r.returncode or got != GOOD or not drv or not (drv & 4):
                    print(f"FALCON IDE FAIL: EmuTOS {label} AUTO marker {got}, "
                          f"_drvbits {drv}\n{r.stderr[-2000:]}", file=sys.stderr)
                    failures += 1
                elif "Falcon IDE: 1 partition(s) detected" not in out:
                    print(f"FALCON IDE FAIL: {label} partition not counted for GEMDOS", file=sys.stderr)
                    failures += 1
                else:
                    print(f"FALCON IDE PASS: EmuTOS 512k mounted {label} on C: "
                          f"(_drvbits ${drv:08X}) and ran C:\\AUTO\\FIDE.PRG; one partition "
                          "counted for GEMDOS", flush=True)
        else:
            print(f"FALCON IDE SKIP: {args.emutos.name} missing (EmuTOS case)")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
