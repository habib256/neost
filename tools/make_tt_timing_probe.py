#!/usr/bin/env python3
"""Stimuli pré-TOS pour un analyseur logique sur TT030. Chaque cas démarre à froid."""
import argparse
from pathlib import Path

from timing_extended import Assembler


CASES = ("vga-hold", "vga-mode", "ecl", "iack", "dma")
SCREEN = 0x10000
MARKER = 0x1000


def video(a, case):
    # [B] Atari TT030 Hardware Reference Manual III.8 et V. Le mode TT-medium
    # couvre 480 lignes de 320 octets, le TT-high 960 de 160 octets.
    a.w(0x207C); a.long(SCREEN)              # MOVEA.L #écran,A0
    a.w(0x303C, 38400 - 1, 0x7200)
    a.label("clear")
    a.w(0x20C1)                             # MOVE.L D1,(A0)+
    a.branch(0x51C8, "clear")               # DBRA D0
    mono = case == "ecl"
    pitch, lines, group = (160, 960, 2) if mono else (320, 480, 8)
    a.w(0x207C); a.long(SCREEN + pitch - group)
    a.w(0x303C, lines - 1)
    a.label("stripe")
    a.w(0x30BC, 0xFFFF, 0x41E8, pitch)     # seize derniers pixels d'indice 1
    a.branch(0x51C8, "stripe")
    a.byte(0x8201, SCREEN >> 16)
    a.byte(0x8203, 0)
    a.byte(0x820D, 0)
    a.word(0x8400, 0x00F); a.word(0x8402, 0xF00)  # fond bleu, bande rouge
    mode = 0x0600 if mono else (0x8400 if case == "vga-hold" else 0x0400)
    a.word(0x8262, mode)


def interrupt_sequence(a):
    # Deux Timer A avec vecteurs distincts, puis TX-empty du SCC B.
    a.byte(0x8E01, 0); a.byte(0x8E0D, 0x60)
    for offset, vector, n in ((0, 0x40, 1), (0x80, 0x50, 2)):
        a.vector((vector + 13) * 4, f"irq{n}")
        for reg, value in ((0x19, 0), (7, 0), (9, 0), (0x17, vector),
                           (0x1F, 64), (7, 0x20), (0x13, 0x20), (0x19, 1)):
            a.byte(0xFA00 + offset + reg, value)
        a.w(0x46FC, 0x2500)
        a.label(f"wait{n}")
        a.w(0x0C78, n, MARKER)
        a.branch(0x6600, f"wait{n}")
        a.w(0x46FC, 0x2700)
    a.vector(0xA0 * 4, "irq3")
    for control, reg, value in ((0x8C81, 9, 0xC0), (0x8C81, 2, 0xA0),
                                (0x8C81, 9, 8), (0x8C85, 4, 4),
                                (0x8C85, 1, 2), (0x8C85, 5, 0x68)):
        a.byte(control, reg); a.byte(control, value)
    a.byte(0x8C87, 0x55)
    a.w(0x46FC, 0x2400)
    a.label("wait3")
    a.w(0x0C78, 3, MARKER)
    a.branch(0x6600, "wait3")
    a.w(0x46FC, 0x2700)


def dma_sequence(a):
    # Bus SCSI isolé, cible 0. INQUIRY ne lit ni n'écrit de secteur.
    # [B] NCR5380 Design Manual §9, sélection et poignée de main REQ/ACK.
    ncr = 0x8781

    def wait_bit(address, bit, high, name):
        a.label(name)
        a.w(0x0838, bit, address)            # BTST #n,abs.w
        a.branch(0x6700 if high else 0x6600, name)

    def ack(write_data, name):
        drive = int(write_data)
        a.byte(ncr + 2, 0x10 | drive)
        wait_bit(ncr + 8, 5, False, name)
        a.byte(ncr + 2, drive)

    def dma_regs(base, addr, count):
        for reg, number in ((base, addr), (base + 8, count)):
            for i, byte in enumerate(number.to_bytes(4, "big")):
                a.byte(reg + 2 * i, byte)

    wait_bit(ncr + 8, 6, False, "bus_free")
    a.byte(ncr, 0x81); a.byte(ncr + 2, 5)
    wait_bit(ncr + 8, 6, True, "selected")
    a.byte(ncr + 2, 1)
    a.byte(ncr + 6, 2)
    for i, byte in enumerate((0x12, 0, 0, 0, 36, 0)):
        wait_bit(ncr + 8, 5, True, f"cmd_req{i}")
        a.byte(ncr, byte)
        ack(True, f"cmd_ack{i}")
    a.byte(ncr + 2, 0); a.byte(ncr + 6, 1)
    wait_bit(ncr + 8, 5, True, "data_req")
    # Le SCC transmet un tampon connu du framebuffer sur Serial 2, en
    # parallèle à INQUIRY et aux lectures ST-RAM du CPU en boucle ci-dessous.
    a.byte(0x8800, 7); a.byte(0x8802, 0xFF)
    a.byte(0x8800, 14); a.byte(0x8802, 0xFF)
    for reg, val in ((9, 0xC0), (4, 4), (5, 0x68), (11, 0x50),
                     (12, 2), (13, 0), (14, 3), (1, 0xC0)):
        a.byte(0x8C81, reg); a.byte(0x8C81, val)
    dma_regs(0x8C01, SCREEN, 1024)
    dma_regs(0x8701, 0x40000, 36)
    # Déclencher juste après une progression du compteur vidéo. Capturer DE
    # sur la carte pour connaître la phase exacte des deux requêtes.
    a.w(0x1038, 0x8209)
    a.label("video_fetch")
    a.w(0xB038, 0x8209)                     # CMP.B compteur vidéo,D0
    a.branch(0x6700, "video_fetch")
    a.byte(ncr + 4, 0x0A); a.byte(ncr + 14, 0)
    a.byte(0x8C15, 3); a.byte(0x8715, 2)
    a.label("traffic")
    a.w(0x2039); a.long(SCREEN)
    a.w(0x0838, 6, 0x8715)
    a.branch(0x6700, "traffic")
    a.byte(ncr + 4, 0); a.byte(0x8715, 0)
    for phase, name in ((3, "status"), (7, "message")):
        a.byte(ncr + 6, phase)
        wait_bit(ncr + 8, 5, True, name + "_req")
        a.w(0x1038, ncr)                    # octet de statut / fin de commande
        a.w(0x11C0, MARKER + (4 if phase == 3 else 5))
        ack(False, name + "_ack")
    a.label("scc_traffic")
    a.w(0x2039); a.long(SCREEN)
    a.w(0x0838, 6, 0x8C15)
    a.branch(0x6700, "scc_traffic")


def cartridge(case):
    a = Assembler()
    a.w(0x46FC, 0x2700, 0x4FF8, 0x4000, 0x7000)
    a.w(0x4E7B, 0x0002, 0x4E7B, 0x0801)  # caches coupés, vecteurs à zéro
    a.address(MARKER, 0)
    a.word(MARKER + 4, 0)
    if case == "iack":
        interrupt_sequence(a)
    else:
        video(a, case)
        if case == "dma":
            dma_sequence(a)
    a.word(MARKER + 2, 0x5454)
    if case == "vga-mode":
        # Alterner pendant le balayage sans se caler sur une phase supposée.
        # L'analyseur date l'écriture $FF8262 par rapport à DE et HSYNC.
        a.label("sweep")
        for index, mode in enumerate((0x0400, 0x0700)):
            a.word(0x8262, mode)
            a.w(0x703E)
            a.label(f"delay{index}")
            a.branch(0x51C8, f"delay{index}")
        a.branch(0x6000, "sweep")
    a.label("done")
    a.w(0x4E72, 0x2700); a.branch(0x6000, "done")
    if case == "iack":
        for n in (1, 2, 3):
            a.label(f"irq{n}")
            a.word(MARKER, n)               # première instruction du gestionnaire
            if n < 3:
                a.byte(0xFA19 if n == 1 else 0xFA99, 0)
            else:
                a.byte(0x8C85, 0x28); a.byte(0x8C85, 0x38)
            a.w(0x4E73)
    return a.finish()[0]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=CASES)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.write_bytes(cartridge(args.case).ljust(65536, b"\xff"))
