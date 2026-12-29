#!/usr/bin/env python3
"""Lecteur de CD-ROM : ATAPI sur l'IDE du Falcon030, cible SCSI du TT030 et du Falcon030.

Aucun pilote CD libre n'est garanti : le banc forge lui-même une ISO 9660 minimale (un fichier
témoin) et une cartouche de diagnostic 68030 qui fait le travail d'un pilote, registre par
registre :
  ATAPI (Falcon, maître puis esclave derrière un disque ATA) : sortie de reset par IOA7 du PSG,
     signature 14h/EBh, IDENTIFY DEVICE refusé, IDENTIFY PACKET DEVICE, puis des commandes
     PACKET (paquet de 12 octets, DRQ sans INTRQ, blocs DRQ bornés par le compte d'octets,
     INTRQ sur GPIP5) : unit attention, REQUEST SENSE, INQUIRY, READ CAPACITY, READ TOC (LBA et
     MSF), MODE SENSE(10) page 2Ah, READ(10) du descripteur de volume, du répertoire racine et
     du fichier témoin (ses adresses lues dans l'ISO par le 68030), READ SUB-CHANNEL, PREVENT
     puis éjection refusée, éjection, NOT READY, rechargement, LBA hors disque, DEVICE RESET ;
  SCSI (TT par ses registres $FF8781, Falcon par $FF8604/06) : les mêmes commandes en PIO.
Le bus IDE porte DD7-0 en octet pair du flux : le 68030 retourne chaque mot (ROL.W #8), comme
le ferait un pilote ATAPI du Falcon. La mémoire vidée en fin de course est jugée ici.

Audio CD : un disque mixte forgé (.cue : la même ISO en piste 1, un sinus de 441 Hz en piste 2,
voie droite opposée) est joué par PLAY AUDIO(10) ; le sous-canal doit passer de 11h à 13h puis
15h, et le dump son (--sound-dump) doit porter 2 s de sinus : en sortie ligne sur TT et Falcon,
par la prise micro et l'ADC du codec du Falcon (--cd-audio mic, $FF8938 = 0), par « Audio In »
mêlée au PSG (--cd-audio audioin, piste en phase : une broche mono), et rien quand le son n'est
pas branché ou que l'ADC n'écoute pas l'entrée choisie. Puis reprise d'état en pleine lecture.
"""
import argparse
import math
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from timing_extended import Assembler

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
BASE = 0x100000
MARKER, SIG, RES, ID, PKTS = BASE, BASE + 0x10, BASE + 0x100, BASE + 0x400, BASE + 0x600
SENSE1, SENSE2, SENSE3, SENSE4 = BASE + 0x800, BASE + 0x820, BASE + 0x840, BASE + 0x860
INQ, CAP, SUB, MODE = BASE + 0x880, BASE + 0x8C0, BASE + 0x8D0, BASE + 0x900
TOC, TOCMSF, FILELEN = BASE + 0x940, BASE + 0x960, BASE + 0x980
PVD, DIR, FILE, BAD = BASE + 0x1000, BASE + 0x1800, BASE + 0x2000, BASE + 0x4000
DUMP = 0x4800
GOOD = 0x43444F4B        # « CDOK »
BAD_MARK = 0xBAD00000
WITNESS = b"NEOST CD WITNESS"


# --- ISO 9660 minimale ([B] ECMA-119, 2e éd. 1987, § 8.4 et § 9.1) ---------------------------

def both16(v):
    return struct.pack("<H", v) + struct.pack(">H", v)


def both32(v):
    return struct.pack("<I", v) + struct.pack(">I", v)


def dir_record(name: bytes, extent: int, size: int, flags: int) -> bytes:
    rec = bytearray(33 + len(name))
    rec[1] = 0
    rec[2:10] = both32(extent)
    rec[10:18] = both32(size)
    rec[18:25] = bytes([126, 12, 4, 12, 0, 0, 0])        # 2026-12-04 12:00:00 UTC
    rec[25] = flags
    rec[28:32] = both16(1)
    rec[32] = len(name)
    rec[33:] = name
    if len(rec) % 2:
        rec += b"\0"
    rec[0] = len(rec)
    return bytes(rec)


def iso_image(witness: bytes) -> tuple:
    """Rend (image, LBA du fichier témoin). Racine au bloc 20, fichier au bloc 21."""
    file_blocks = (len(witness) + 2047) // 2048
    total = 21 + file_blocks + 3                         # quelques blocs de marge en fin
    img = bytearray(total * 2048)

    def put(lba, data):
        img[lba * 2048:lba * 2048 + len(data)] = data

    root = dir_record(b"\0", 20, 2048, 2)
    pvd = bytearray(2048)
    pvd[0] = 1
    pvd[1:6] = b"CD001"
    pvd[6] = 1
    pvd[8:40] = b"NEOST".ljust(32)
    pvd[40:72] = b"NEOST_CD".ljust(32)
    pvd[80:88] = both32(total)
    pvd[120:124] = both16(1)
    pvd[124:128] = both16(1)
    pvd[128:132] = both16(2048)
    pvd[132:140] = both32(10)
    pvd[140:144] = struct.pack("<I", 18)
    pvd[148:152] = struct.pack(">I", 19)
    pvd[156:190] = root
    pvd[190:813] = b" " * (813 - 190)
    for at in (813, 830, 847, 864):
        pvd[at:at + 17] = b"0" * 16 + b"\0"
    pvd[881] = 1
    put(16, pvd)
    put(17, bytes([255]) + b"CD001" + bytes([1]))
    put(18, bytes([1, 0]) + struct.pack("<I", 20) + struct.pack("<H", 1) + b"\0\0")
    put(19, bytes([1, 0]) + struct.pack(">I", 20) + struct.pack(">H", 1) + b"\0\0")
    put(20, dir_record(b"\0", 20, 2048, 2) + dir_record(b"\1", 20, 2048, 2)
        + dir_record(b"WITNESS.TXT;1", 21, len(witness), 0))
    put(21, witness)
    return bytes(img), 21


# --- Cartouche --------------------------------------------------------------------------------

class Cart(Assembler):
    def mark(self, step):
        self.w(0x23FC); self.long(BAD_MARK | step); self.long(MARKER)   # MOVE.L #,abs.L

    def lea(self, an, addr):
        self.w(0x41F9 | an << 9); self.long(addr)                      # LEA abs.L,An

    def copy(self, src_label, dst, n):
        """Recopie n octets du code (label relatif au PC) en RAM."""
        self.branch(0x43FA, src_label)                     # LEA src(PC),A1
        self.lea(2, dst)
        self.w(0x323C, n - 1)                                           # MOVE.W #n-1,D1
        top = f"cp{len(self.code)}"
        self.label(top)
        self.w(0x14D9)                                                  # MOVE.B (A1)+,(A2)+
        self.branch(0x51C9, top)                                        # DBRA D1,top

    def data(self, label, blob):
        self.label(label)
        self.code.extend(blob)
        if len(self.code) % 2:
            self.code.append(0)


def iso_walk(a: Cart, send, file_pkt: int):
    """Le 68030 suit l'ISO : racine lue dans le PVD, troisième entrée du répertoire."""
    a.w(0x2039); a.long(PVD + 156 + 6)                  # MOVE.L PVD+162,D0 : racine (BE)
    a.w(0x23C0); a.long(PKTS + 12 * 9 + 2)              # MOVE.L D0,LBA du paquet 9
    send(9, DIR)
    a.lea(4, DIR)
    a.w(0x7200)                                         # MOVEQ #0,D1
    a.w(0x1214); a.w(0xD8C1)                            # MOVE.B (A4),D1 ; ADDA.W D1,A4 (« . »)
    a.w(0x1214); a.w(0xD8C1)                            # (« .. »)
    a.w(0x202C, 6)                                      # MOVE.L 6(A4),D0 : étendue (BE)
    a.w(0x23C0); a.long(PKTS + 12 * file_pkt + 2)
    a.w(0x242C, 14)                                     # MOVE.L 14(A4),D2 : taille (BE)
    a.w(0x23C2); a.long(FILELEN)                        # MOVE.L D2,FILELEN
    a.w(0x0682); a.long(2047)                           # ADDI.L #2047,D2
    a.w(0x720B); a.w(0xE2AA)                            # MOVEQ #11,D1 ; LSR.L D1,D2
    a.w(0x13C2); a.long(PKTS + 12 * file_pkt + 8)       # MOVE.B D2,octet 8
    a.w(0xE04A)                                         # LSR.W #8,D2
    a.w(0x13C2); a.long(PKTS + 12 * file_pkt + 7)       # MOVE.B D2,octet 7
    send(file_pkt, FILE)
    a.w(0x0CB9); a.long(struct.unpack(">I", WITNESS[:4])[0]); a.long(FILE)   # CMPI.L #'NEOS',FILE
    a.branch(0x6600, "halt")
    a.w(0x0CB9); a.long(struct.unpack(">I", WITNESS[4:8])[0]); a.long(FILE + 4)
    a.branch(0x6600, "halt")


# Commandes du banc : (CDB, tampon de destination). Les indices 9 et 10 sont complétés par le
# 68030 (LBA du répertoire, puis LBA et longueur du fichier).
def commands(last_lba_plus: int):
    return [
        (bytes([0x00]), BAD),                               # 0 TEST UNIT READY : unit attention
        (bytes([0x03, 0, 0, 0, 18]), SENSE1),               # 1 REQUEST SENSE
        (bytes([0x00]), BAD),                               # 2 TEST UNIT READY : prêt
        (bytes([0x12, 0, 0, 0, 36]), INQ),                  # 3 INQUIRY
        (bytes([0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0]), CAP),    # 4 READ CAPACITY
        (bytes([0x43, 0, 0, 0, 0, 0, 0, 0, 32, 0]), TOC),   # 5 READ TOC, LBA
        (bytes([0x43, 2, 0, 0, 0, 0, 0, 0, 32, 0]), TOCMSF),   # 6 READ TOC, MSF
        (bytes([0x5A, 0, 0x2A, 0, 0, 0, 0, 0, 64, 0]), MODE),  # 7 MODE SENSE(10) 2Ah
        (bytes([0x28, 0, 0, 0, 0, 16, 0, 0, 1, 0]), PVD),   # 8 READ(10) LBA 16 : PVD
        (bytes([0x28, 0, 0, 0, 0, 0, 0, 0, 1, 0]), DIR),    # 9 READ(10) racine (LBA posé)
        (bytes([0x28, 0, 0, 0, 0, 0, 0, 0, 0, 0]), FILE),   # 10 READ(10) témoin (LBA, longueur)
        (bytes([0x42, 0, 0x40, 1, 0, 0, 0, 0, 16, 0]), SUB),   # 11 READ SUB-CHANNEL, position
        (bytes([0x1E, 0, 0, 0, 1, 0]), BAD),                # 12 PREVENT
        (bytes([0x1B, 0, 0, 0, 2, 0]), BAD),                # 13 éjection : refusée
        (bytes([0x03, 0, 0, 0, 18]), SENSE2),               # 14 REQUEST SENSE
        (bytes([0x1E, 0, 0, 0, 0, 0]), BAD),                # 15 ALLOW
        (bytes([0x1B, 0, 0, 0, 2, 0]), BAD),                # 16 éjection
        (bytes([0x00]), BAD),                               # 17 TEST UNIT READY : pas de disque
        (bytes([0x03, 0, 0, 0, 18]), SENSE3),               # 18 REQUEST SENSE
        (bytes([0x1B, 0, 0, 0, 3, 0]), BAD),                # 19 chargement
        (bytes([0x00]), BAD),                               # 20 TEST UNIT READY : changement possible
        (bytes([0x03, 0, 0, 0, 18]), SENSE4),               # 21 REQUEST SENSE
        (bytes([0x00]), BAD),                               # 22 TEST UNIT READY : prêt
        (bytes([0x28, 0, 0, 0, 0, last_lba_plus, 0, 0, 1, 0]), BAD),   # 23 READ hors disque
    ]


def scsi_length(op):
    return (6, 10, 10, 6, 16, 12, 6, 6)[op >> 5]


def default_body(cmds):
    """Programme du banc de données : commandes 0-8, parcours de l'ISO, commandes 11-23."""
    def body(a, send):
        for i in range(9):
            send(i, cmds[i][1])
        iso_walk(a, send, 10)
        a.mark(4)
        for i in range(11, len(cmds)):
            send(i, cmds[i][1])
    return body


def atapi_cart(cmds, head: int, body=None, preamble=None) -> bytes:
    """Pilote ATAPI minimal : A0 = $FFF00000 (base du port IDE), A3 = résultats."""
    a = Cart()
    a.w(0x46FC, 0x2700)                                  # MOVE #$2700,SR
    if preamble:
        preamble(a)
    a.mark(1)
    a.copy("packets", PKTS, 12 * len(cmds))
    a.lea(0, 0xFFF00000)
    a.lea(3, RES)
    # [B] Schéma rév. A feuille 2 : IOA7 → RESET- ; port A en sortie, IOA7 à 0.
    a.byte(0x8800, 7); a.byte(0x8802, 0xC0)
    a.byte(0x8800, 14); a.byte(0x8802, 0x07)
    a.w(0x117C, head, 0x19)                              # Drive/Head
    a.label("rst"); a.w(0x0828, 7, 0x39); a.branch(0x6600, "rst")   # BTST #7,Alt ; BNE
    a.mark(2)
    a.lea(4, SIG)
    for reg in (0x1D, 0x05, 0x09, 0x0D, 0x11, 0x15, 0x19):
        a.w(0x18E8, reg)                                 # MOVE.B d16(A0),(A4)+
    a.w(0x117C, 0x00, 0x39)                              # nIEN = 0
    # IDENTIFY DEVICE : refusé avec la signature.
    a.w(0x117C, 0, 0x11); a.w(0x117C, 0, 0x15)
    a.w(0x117C, 0xEC, 0x1D)
    a.label("ec"); a.w(0x0828, 7, 0x39); a.branch(0x6600, "ec")
    for reg in (0x1D, 0x05, 0x11, 0x15):
        a.w(0x18E8, reg)
    # IDENTIFY PACKET DEVICE : 256 mots en valeur (sans retournement).
    a.w(0x117C, 0xA1, 0x1D)
    a.label("a1"); a.w(0x0828, 7, 0x39); a.branch(0x6600, "a1")
    a.w(0x0838, 5, 0xFA01); a.w(0x57DC)                  # BTST #5,GPIP ; SEQ (A4)+ : INTRQ ?
    a.w(0x18E8, 0x1D)                                    # Status (acquitte)
    a.lea(2, ID)
    a.w(0x323C, 255)
    a.label("idw"); a.w(0x34D0); a.branch(0x51C9, "idw")  # MOVE.W (A0),(A2)+ ; DBRA
    a.w(0x18E8, 0x1D)
    if body is None:
        # Données seulement, pour conserver la chronologie du banc audio.
        # [B] ATA/ATAPI-4 § 8.37 : tester les limites du PIO puis revenir
        # au défaut après deux erreurs, sur le maître comme sur l’esclave.
        a.lea(4, SIG + 17)
        for mode in (0x0A, 0x0B, 0x20, 0):
            label = f"mode{mode}"
            a.w(0x117C, 3, 0x05)
            a.w(0x117C, mode, 0x09)
            a.w(0x117C, 0xEF, 0x1D)
            a.label(label); a.w(0x0828, 7, 0x39); a.branch(0x6600, label)
            a.w(0x18E8, 0x1D); a.w(0x18E8, 0x05)
    a.mark(3)

    def send(i, dest, limit=0x0800):
        a.lea(1, PKTS + 12 * i)
        a.lea(2, dest)
        a.w(0x3E3C, limit)                               # MOVE.W #limit,D7
        a.branch(0x6100, "atapi")                        # BSR atapi

    (body or default_body(cmds))(a, send)
    a.mark(5)
    # DEVICE RESET : signature, Status 00h.
    a.lea(4, SIG + 14)
    a.w(0x117C, 0x08, 0x1D)
    a.label("dr"); a.w(0x0828, 7, 0x39); a.branch(0x6600, "dr")
    for reg in (0x1D, 0x11, 0x15):
        a.w(0x18E8, reg)
    a.w(0x23FC); a.long(GOOD); a.long(MARKER)
    a.label("halt"); a.w(0x4E72, 0x2700); a.branch(0x6000, "halt")

    # --- Sous-programme : une commande PACKET (A1 paquet, A2 tampon, D7 limite) ----------
    a.label("atapi")
    a.w(0x7A00); a.w(0x7C00); a.w(0x7600)               # MOVEQ #0,D5/D6/D3
    a.label("w0"); a.w(0x0828, 7, 0x39); a.branch(0x6600, "w0")
    a.w(0x117C, head, 0x19)
    a.w(0x117C, 0, 0x05)                                 # Features : PIO
    a.w(0x1147, 0x11)                                    # MOVE.B D7,$11(A0) : limite, octet bas
    a.w(0x3007); a.w(0xE048); a.w(0x1140, 0x15)          # MOVE.W D7,D0 ; LSR.W #8,D0 ; MOVE.B D0,$15(A0)
    a.w(0x117C, 0xA0, 0x1D)                              # PACKET
    a.label("w1"); a.w(0x0828, 7, 0x39); a.branch(0x6600, "w1")
    a.w(0x1028, 0x39)                                    # MOVE.B $39(A0),D0 : Alt Status
    a.w(0x1740, 12)                                      # MOVE.B D0,12(A3)
    a.w(0x1768, 0x09, 13)                                # MOVE.B $09(A0),13(A3) : raison
    a.w(0x0838, 5, 0xFA01); a.w(0x57EB, 14)              # BTST #5,GPIP ; SEQ 14(A3) : INTRQ ?
    a.w(0x0800, 3); a.branch(0x6700, "done")             # BTST #3,D0 ; BEQ done (refusé)
    a.w(0x7205)                                          # MOVEQ #5,D1
    a.label("pk"); a.w(0x3019); a.w(0xE158); a.w(0x3080); a.branch(0x51C9, "pk")   # paquet retourné
    a.label("loop")
    a.label("w2"); a.w(0x0828, 7, 0x39); a.branch(0x6600, "w2")
    a.w(0x0838, 5, 0xFA01); a.branch(0x6600, "noirq"); a.w(0x5246)   # INTRQ → ADDQ.W #1,D6
    a.label("noirq")
    a.w(0x1028, 0x1D)                                    # MOVE.B $1D(A0),D0 : Status
    a.w(0x0800, 3); a.branch(0x6700, "done2")
    a.w(0x5243)                                          # ADDQ.W #1,D3 : un bloc DRQ
    a.w(0x7200); a.w(0x1228, 0x15); a.w(0xE149); a.w(0x1228, 0x11)   # D1 = compte d'octets
    a.w(0xDA81)                                          # ADD.L D1,D5
    a.w(0x5241); a.w(0xE249); a.w(0x5341)                # mots − 1
    a.label("rd"); a.w(0x3010); a.w(0xE158); a.w(0x34C0); a.branch(0x51C9, "rd")   # données retournées
    a.branch(0x6000, "loop")
    a.label("done"); a.w(0x1028, 0x1D)
    a.label("done2")
    a.w(0x1680)                                          # MOVE.B D0,(A3) : statut final
    a.w(0x1768, 0x05, 1)                                 # Error
    a.w(0x1768, 0x09, 2)                                 # raison
    a.w(0x3743, 4); a.w(0x3746, 6); a.w(0x2745, 8)       # blocs, INTRQ, octets
    a.w(0x47EB, 16)                                      # LEA 16(A3),A3
    a.w(0x4E75)
    pkts = b"".join(c.ljust(12, b"\0") for c, _ in cmds)
    a.data("packets", pkts)
    return a.finish()[0]


def scsi_cart(cmds, target: int, falcon: bool, body=None, preamble=None) -> bytes:
    """Pilote SCSI minimal en PIO. TT : registres du 5380 en $FF8781 + 2n ; Falcon : $FF8606
    choisit le registre ($88 + n, bit HDC), $FF8604 le lit ou l'écrit, comme bios/scsi.c
    d'EmuTOS."""
    a = Cart()
    ncr = lambda n: 0x8781 + 2 * n

    def wr(n, v):
        if falcon:
            a.w(0x31FC, 0x88 | n, 0x8606); a.w(0x31FC, v, 0x8604)
        else:
            a.byte(ncr(n), v)

    def rd_d0(n):
        if falcon:
            a.w(0x31FC, 0x88 | n, 0x8606); a.w(0x3038, 0x8604)       # MOVE.W $8604,D0
        else:
            a.w(0x1038, ncr(n))                                      # MOVE.B ncr,D0

    a.w(0x46FC, 0x2700)
    if preamble:
        preamble(a)
    a.mark(1)
    a.copy("packets", PKTS, 12 * len(cmds))
    a.lea(3, RES)
    wr(1, 0x80); wr(1, 0x00)                             # RST du bus SCSI
    rd_d0(7)
    a.mark(3)

    def send(i, dest, limit=0):
        a.lea(1, PKTS + 12 * i)
        a.lea(2, dest)
        a.w(0x7C00 | (scsi_length(cmds[i][0][0]) - 1))   # MOVEQ #len-1,D6
        a.branch(0x6100, "scsi")

    (body or default_body(cmds))(a, send)
    if falcon:
        a.w(0x31FC, 0x0080, 0x8606)                      # registre de la disquette
    a.w(0x23FC); a.long(GOOD); a.long(MARKER)
    a.label("halt"); a.w(0x4E72, 0x2700); a.branch(0x6000, "halt")

    # --- Sous-programme : une commande (A1 CDB, D6 longueur − 1, A2 tampon) ----------------
    a.label("scsi")
    a.w(0x7A00)                                          # MOVEQ #0,D5 : octets reçus
    wr(3, 0); wr(4, 0); wr(2, 0)
    wr(0, 0x80 | (1 << target)); wr(1, 0x05)             # sélection sans arbitrage
    a.label("bsy"); rd_d0(4); a.w(0x0800, 6); a.branch(0x6700, "bsy")
    wr(1, 0x01)
    wr(3, 0x02)                                          # TCR : COMMAND
    a.label("cmd")
    a.label("creq"); rd_d0(4); a.w(0x0800, 5); a.branch(0x6700, "creq")
    if falcon:
        a.w(0x31FC, 0x88, 0x8606); a.w(0x7000); a.w(0x1019); a.w(0x31C0, 0x8604)   # (A1)+ → reg 0
    else:
        a.w(0x11D9, ncr(0))                              # MOVE.B (A1)+,ncr0
    wr(1, 0x11); wr(1, 0x01)
    a.branch(0x51CE, "cmd")                              # DBRA D6,cmd
    wr(1, 0x00)
    a.label("ph")
    rd_d0(4)
    a.w(0x0800, 6); a.branch(0x6700, "free")             # BSY retombé : bus libre
    a.w(0x0800, 5); a.branch(0x6700, "ph")               # attendre REQ
    a.w(0xE408); a.w(0x0200, 7)                          # LSR.B #2,D0 ; ANDI.B #7,D0
    a.w(0x1200)                                          # MOVE.B D0,D1 : phase
    if falcon:
        a.w(0x31FC, 0x8B, 0x8606); a.w(0x3001); a.w(0x31C0, 0x8604)   # TCR = phase
    else:
        a.w(0x11C1, ncr(3))                              # MOVE.B D1,ncr3
    rd_d0(0)                                             # octet de la phase
    a.w(0x0C01, 1); a.branch(0x6600, "nd")               # CMPI.B #1,D1 : DATA IN ?
    a.w(0x14C0); a.w(0x5285)                             # MOVE.B D0,(A2)+ ; ADDQ.L #1,D5
    a.branch(0x6000, "ack")
    a.label("nd")
    a.w(0x0C01, 3); a.branch(0x6600, "nm")               # STATUS
    a.w(0x1680)                                          # MOVE.B D0,(A3)
    a.branch(0x6000, "ack")
    a.label("nm")
    a.w(0x1740, 1)                                       # MESSAGE IN : MOVE.B D0,1(A3)
    a.label("ack")
    wr(1, 0x10); wr(1, 0x00)
    a.branch(0x6000, "ph")
    a.label("free")
    a.w(0x2745, 8)                                       # MOVE.L D5,8(A3)
    a.w(0x47EB, 16)
    a.w(0x4E75)
    pkts = b"".join(c.ljust(12, b"\0") for c, _ in cmds)
    a.data("packets", pkts)
    return a.finish()[0]


# --- Audio CD ---------------------------------------------------------------------------------
# Disque mixte forgé : piste 1 = l'ISO du banc (MODE1/2048), piste 2 = AUDIO, sinus de 441 Hz
# (100 paires par période à 44 100 Hz), voie droite opposée à la gauche, amplitude 16 000.
# Le 68030 joue PLAY_BLOCKS secteurs de la piste 2 (PLAY AUDIO(10), adresse lue dans la TOC),
# interroge READ SUB-CHANNEL jusqu'à la fin, puis relit le PVD de la piste de données.
AUDIO_BLOCKS, PLAY_BLOCKS, SINE_HZ, SINE_AMP = 300, 150, 441, 16000
POLLS = BASE + 0x9A0
SUB2, SUB3 = BASE + 0x9C0, BASE + 0x9E0


def audio_track(in_phase: bool = False) -> bytes:
    """Sinus de 441 Hz ; voie droite opposée (défaut) ou en phase (in_phase : une entrée
    mono, comme « Audio In » du Falcon, mêle les deux voies et annulerait des voies opposées)."""
    pcm = bytearray()
    for n in range(AUDIO_BLOCKS * 588):
        v = int(round(SINE_AMP * math.sin(2 * math.pi * n / 100)))
        pcm += struct.pack("<hh", v, v if in_phase else -v)
    return bytes(pcm)


def audio_commands(data_blocks: int):
    return [
        (bytes([0x00]), BAD),                                           # 0 TEST UNIT READY : UA
        (bytes([0x03, 0, 0, 0, 18]), SENSE1),                           # 1 REQUEST SENSE
        (bytes([0x00]), BAD),                                           # 2 TEST UNIT READY
        (bytes([0x43, 0, 0, 0, 0, 0, 0, 0, 32, 0]), TOC),               # 3 READ TOC
        (bytes([0x45, 0, 0, 0, 0, 0, 0, 0, PLAY_BLOCKS, 0]), BAD),      # 4 PLAY AUDIO(10) (LBA posé)
        (bytes([0x42, 0, 0x40, 1, 0, 0, 0, 0, 16, 0]), SUB),            # 5 READ SUB-CHANNEL
        (bytes([0x42, 0, 0x40, 1, 0, 0, 0, 0, 16, 0]), SUB2),           # 6 … jusqu'à la fin
        (bytes([0x42, 0, 0x40, 1, 0, 0, 0, 0, 16, 0]), SUB3),           # 7 statut suivant
        (bytes([0x28, 0, 0, 0, 0, 16, 0, 0, 1, 0]), PVD),               # 8 READ(10) PVD
    ]


def audio_body(cmds):
    def body(a, send):
        a.w(0x42B9); a.long(POLLS)                                      # CLR.L POLLS
        for i in range(4):
            send(i, cmds[i][1])
        # LBA de la piste 2 : 2e descripteur de la TOC (octets 4-7) → paquet 4, octets 2-5.
        a.w(0x2039); a.long(TOC + 4 + 8 + 4)                            # MOVE.L TOC+16,D0
        a.w(0x23C0); a.long(PKTS + 12 * 4 + 2)                          # MOVE.L D0,paquet 4
        send(4, cmds[4][1])
        send(5, cmds[5][1])
        a.label("poll")
        a.lea(3, RES + 16 * 6)
        send(6, cmds[6][1])
        a.w(0x52B9); a.long(POLLS)                                      # ADDQ.L #1,POLLS
        a.w(0x0C39, 0x0011); a.long(SUB2 + 1)                           # CMPI.B #$11,SUB2+1
        a.branch(0x6700, "poll")                                        # BEQ poll
        a.lea(3, RES + 16 * 7)
        send(7, cmds[7][1])
        send(8, cmds[8][1])
    return body


def falcon_mic_preamble(a):
    """Codec du Falcon : ADC sur la prise micro des deux voies ($FF8938 = 0), cadence STE
    50 kHz ($FF8921 = 3) pour sortir le codec du silence ; additionneur ADC + matrice (reset)."""
    a.byte(0x8938, 0x00)
    a.byte(0x8921, 0x03)


def falcon_unmute_preamble(a):
    """Codec sorti du silence ($FF8921 = 3), ADC laissé sur le PSG ($FF8938 = 3, valeur du reset)."""
    a.byte(0x8921, 0x03)


def judge_audio(mem: bytes, iso: bytes, data_blocks: int, atapi: bool) -> list:
    at = lambda addr, n=1: mem[addr - BASE:addr - BASE + n]
    u32 = lambda addr: struct.unpack(">I", at(addr, 4))[0]
    errors = []

    def want(label, got, expected):
        if got != expected:
            errors.append(f"{label}: got {got!r}, expected {expected!r}")

    want("marker", u32(MARKER), GOOD)
    good = 0x40 if atapi else 0x00
    toc = at(TOC, 28)
    want("3 READ TOC: tracks 1-2, data then audio, lead-out",
         toc, struct.pack(">HBB", 26, 1, 2) + bytes([0, 0x14, 1, 0]) + struct.pack(">I", 0)
         + bytes([0, 0x10, 2, 0]) + struct.pack(">I", data_blocks)
         + bytes([0, 0x10, 0xAA, 0]) + struct.pack(">I", data_blocks + AUDIO_BLOCKS))
    want("4 PLAY AUDIO(10): GOOD", at(RES + 16 * 4)[0], good)
    sub = at(SUB, 16)
    want("5 READ SUB-CHANNEL: playing (11h), track 2 index 1, ADR/control 10h",
         (sub[1], sub[5], sub[6], sub[7]), (0x11, 0x10, 2, 1))
    sub2, sub3 = at(SUB2, 16), at(SUB3, 16)
    want("6 READ SUB-CHANNEL at the end: completed (13h), last block played",
         (sub2[1], struct.unpack(">I", sub2[8:12])[0]), (0x13, data_blocks + PLAY_BLOCKS - 1))
    want("7 READ SUB-CHANNEL after: no current status (15h)", sub3[1], 0x15)
    if u32(POLLS) < 10:
        errors.append(f"only {u32(POLLS)} sub-channel polls during the play")
    want("8 READ(10) PVD after the play", at(PVD, 2048), iso[16 * 2048:17 * 2048])
    return errors


def read_wav(path: Path):
    import wave
    with wave.open(str(path), "rb") as w:
        rate, ch, n = w.getframerate(), w.getnchannels(), w.getnframes()
        raw = w.readframes(n)
    vals = struct.unpack(f"<{len(raw) // 2}h", raw)
    return rate, list(vals[0::ch]), list(vals[1::ch]) if ch > 1 else list(vals[0::ch])


def judge_sound(wav: Path, expect_on: bool, min_rms: float, in_phase: bool = False) -> tuple:
    """Rend (erreurs, mesures). Le sinus doit occuper ≈ PLAY_BLOCKS/75 s, à 441 Hz, voies opposées
    (in_phase : voies égales, cas d'une entrée mono)."""
    rate, left, right = read_wav(wav)
    win = rate // 100                                                   # fenêtres de 10 ms
    rms = []
    for k in range(len(left) // win):
        seg = left[k * win:(k + 1) * win]
        rms.append(math.sqrt(sum(v * v for v in seg) / win) / 32768.0)
    on = [k for k, r in enumerate(rms) if r > (min(0.02, 0.4 * min_rms) if expect_on else 0.02)]
    errors = []
    if not expect_on:
        if on:
            errors.append(f"sound present while the drive's audio is not wired ({len(on)} windows of 10 ms)")
        return errors, f"silence (peak RMS {max(rms or [0]):.4f})"
    if not on:
        return [f"no sound (peak RMS {max(rms or [0]):.4f})"], ""
    first, last = on[0], on[-1]
    dur = (last - first + 1) / 100.0
    expected = PLAY_BLOCKS / 75.0
    if abs(dur - expected) > 0.05:
        errors.append(f"sine lasts {dur:.2f} s, expected {expected:.2f} s ± 0.05")
    lo, hi = (first + 5) * win, (last - 4) * win
    seg_l, seg_r = left[lo:hi], right[lo:hi]
    n = len(seg_l)
    # Goertzel à SINE_HZ : part de la puissance de la voie gauche.
    w0 = 2 * math.pi * SINE_HZ / rate
    c = 2 * math.cos(w0)
    s1 = s2 = 0.0
    for v in seg_l:
        s1, s2 = v + c * s1 - s2, s1
    p_tone = (s1 * s1 + s2 * s2 - c * s1 * s2) * 2 / n
    p_all = sum(v * v for v in seg_l) or 1
    share = p_tone / p_all
    if share < 0.9:
        errors.append(f"441 Hz holds {share:.2f} of the power, expected ≥ 0.9")
    corr = sum(a * b for a, b in zip(seg_l, seg_r)) / math.sqrt((sum(a * a for a in seg_l) * sum(b * b for b in seg_r)) or 1)
    if in_phase and corr < 0.95:
        errors.append(f"right channel should follow the left (mono input, correlation {corr:.3f})")
    elif not in_phase and corr > -0.95:
        errors.append(f"right channel should be the opposite of the left (correlation {corr:.3f})")
    level = math.sqrt(p_all / n) / 32768.0
    if level < min_rms:
        errors.append(f"level {level:.4f} FS RMS, expected ≥ {min_rms:.4f}")
    elif level > 1.6 * min_rms:
        errors.append(f"level {level:.4f} FS RMS, expected ≤ {1.6 * min_rms:.4f}")
    return errors, f"{dur:.2f} s of sine, 441 Hz share {share:.3f}, L/R correlation {corr:.3f}, {level:.4f} FS RMS"


# --- Jugement ---------------------------------------------------------------------------------

def judge(mem: bytes, iso: bytes, witness: bytes, blocks: int, atapi: bool) -> list:
    """Rend la liste des écarts (vide : tout est conforme)."""
    at = lambda addr, n=1: mem[addr - BASE:addr - BASE + n]
    u32 = lambda addr: struct.unpack(">I", at(addr, 4))[0]
    errors = []

    def want(label, got, expected):
        if got != expected:
            errors.append(f"{label}: got {got!r}, expected {expected!r}")

    want("marker", u32(MARKER), GOOD)
    res = lambda i: at(RES + 16 * i, 16)
    status = (lambda i: res(i)[0]) if atapi else (lambda i: res(i)[0])
    # ATAPI : Status final (DRDY 40h, CHK 01h) ; SCSI : octet de statut (00h GOOD, 02h CHECK).
    good, check = (0x40, 0x41) if atapi else (0x00, 0x02)
    if atapi:
        sig = at(SIG, 7)
        want("signature after reset (Status, Error, count, sector, cyl lo/hi, head)",
             sig, bytes([0x00, 0x01, 0x01, 0x01, 0x14, 0xEB, sig[6]]))
        ec = at(SIG + 7, 4)
        want("IDENTIFY DEVICE refused with the signature", ec, bytes([0x41, 0x04, 0x14, 0xEB]))
        ident = at(SIG + 11, 3)
        want("IDENTIFY PACKET DEVICE: INTRQ, DRQ, end", ident, bytes([0xFF, 0x48, 0x40]))
        want("SET FEATURES PIO2, PIO3, DMA0, default (status/error)",
             at(SIG + 17, 8), bytes.fromhex("40 00 41 04 41 04 40 00"))
        word0 = struct.unpack(">H", at(ID, 2))[0]
        want("IDENTIFY PACKET word 0", hex(word0), hex(0x85C0))
        for i in range(len(commands(0))):
            r = res(i)
            if r[12] & 0x01:
                continue                                  # refusé avant le paquet : aucun ici
            want(f"command {i}: packet request DRQ, C/D=1 I/O=0, no INTRQ",
                 (r[12] & 0x88, r[13] & 3, r[14]), (0x08, 1, 0))
    want("0 TEST UNIT READY: unit attention", status(0), check)
    if atapi:
        want("0: sense key UNIT ATTENTION in Error, I/O=C/D=1", (res(0)[1], res(0)[2] & 3), (0x60, 3))
    s1 = at(SENSE1, 18)
    want("1 REQUEST SENSE: 70h, key 6, ASC 29h", (s1[0] & 0x7F, s1[2], s1[12]), (0x70, 6, 0x29))
    want("2 TEST UNIT READY: ready", status(2), good)
    inq = at(INQ, 36)
    want("3 INQUIRY: CD-ROM, removable", inq[:2], bytes([5, 0x80]))
    want("3 INQUIRY: versions", inq[2:4], bytes([0, 0x21]) if atapi else bytes([2, 2]))
    want("4 READ CAPACITY", at(CAP, 8), struct.pack(">II", blocks - 1, 2048))
    toc = at(TOC, 20)
    want("5 READ TOC (LBA)", toc, struct.pack(">HBB", 18, 1, 1) + bytes([0, 0x14, 1, 0]) + struct.pack(">I", 0)
         + bytes([0, 0x14, 0xAA, 0]) + struct.pack(">I", blocks))
    msf = lambda lba: bytes([0, (lba + 150) // 4500, (lba + 150) // 75 % 60, (lba + 150) % 75])
    want("6 READ TOC (MSF)", at(TOCMSF + 8, 4) + at(TOCMSF + 16, 4), msf(0) + msf(blocks))
    mode = at(MODE, 30)
    want("7 MODE SENSE(10) 2Ah: header and page", (mode[0:2], mode[6:8], mode[8:10]),
         (struct.pack(">H", 28 if atapi else 36), bytes([0, 0 if atapi else 8]),
          bytes([0x2A, 0x14]) if atapi else mode[8:10]))
    want("8 READ(10) PVD", at(PVD, 2048), iso[16 * 2048:17 * 2048])
    want("9 READ(10) root directory (LBA from the PVD)", at(DIR, 2048), iso[20 * 2048:21 * 2048])
    want("10 witness length from the directory", u32(FILELEN), len(witness))
    want("10 READ(10) witness file", at(FILE, len(witness)), witness)
    file_blocks = (len(witness) + 2047) // 2048
    want("10 bytes transferred", struct.unpack(">I", res(10)[8:12])[0], file_blocks * 2048)
    if atapi:
        want("10 one DRQ block per 2048 bytes (limit 0800h), one INTRQ each plus status",
             struct.unpack(">HH", res(10)[4:8]), (file_blocks, file_blocks + 1))
    sub = at(SUB, 16)
    want("11 READ SUB-CHANNEL: current position (last block read)", (sub[3], sub[4], sub[5], sub[6], sub[8:12]),
         (12, 1, 0x14, 1, struct.pack(">I", 21 + file_blocks - 1)))
    want("12 PREVENT", status(12), good)
    want("13 eject while prevented: refused", status(13), check)
    s2 = at(SENSE2, 18)
    # [B] SFF-8020i, tables 84 et 85, p. 136 (PDF 150) : clé 02h en ATAPI.
    # [B] MMC rév. 10A, table A.1 : 05h en SCSI.
    want("14 sense: MEDIUM REMOVAL PREVENTED", (s2[2], s2[12], s2[13]), (2 if atapi else 5, 0x53, 0x02))
    want("15-16 ALLOW then eject", (status(15), status(16)), (good, good))
    want("17 TEST UNIT READY without a disc", status(17), check)
    s3 = at(SENSE3, 18)
    want("18 sense: NOT READY, MEDIUM NOT PRESENT", (s3[2], s3[12]), (2, 0x3A))
    want("19-20 load then unit attention", (status(19), status(20)), (good, check))
    s4 = at(SENSE4, 18)
    want("21 sense: NOT READY TO READY", (s4[2], s4[12], s4[13]), (6, 0x28, 0))
    want("22 ready after notification", status(22), good)
    want("23 READ beyond the disc", status(23), check)
    if atapi:
        want("23 Error: ILLEGAL REQUEST and ABRT", res(23)[1], 0x54)
        want("DEVICE RESET: Status 00h, signature", at(SIG + 14, 3), bytes([0x00, 0x14, 0xEB]))
    return errors


def run(cmd, timeout=300):
    return subprocess.run([str(c) for c in cmd], capture_output=True, text=True, timeout=timeout)


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--binary", type=Path, default=HEADLESS)
    p.add_argument("--rom", type=Path, default=ROOT / "roms" / "etos512us.img")
    args = p.parse_args()
    if not args.binary.is_file():
        print(f"Build required: {args.binary}", file=sys.stderr)
        return 2
    if not args.rom.is_file():
        print(f"CD-ROM SKIP: {args.rom} missing")
        return 77
    witness = WITNESS + bytes((i * 37 + 11) & 0xFF for i in range(3000 - len(WITNESS)))
    iso, _ = iso_image(witness)
    blocks = len(iso) // 2048
    cmds = commands(blocks)
    failures = 0
    with tempfile.TemporaryDirectory(prefix="neost-cdrom-") as work:
        d = Path(work)
        image = d / "disc.iso"
        image.write_bytes(iso)
        hd = d / "master.raw"
        hd.write_bytes(bytes(64 * 512))
        cases = [
            ("Falcon ATAPI master", ["--machine", "falcon", "--mem", "4m", "--ide-cd", f"0={image}"],
             atapi_cart(cmds, 0xA0), True),
            ("Falcon ATAPI slave behind an ATA disk",
             ["--machine", "falcon", "--mem", "4m", "--ide", hd, "--ide-cd", f"1={image}"],
             atapi_cart(cmds, 0xB0), True),
            ("TT SCSI target 3", ["--machine", "tt", "--mem", "2m", "--scsi-cd", f"3={image}"],
             scsi_cart(cmds, 3, False), False),
            ("Falcon SCSI target 5", ["--machine", "falcon", "--mem", "4m", "--scsi-cd", f"5={image}"],
             scsi_cart(cmds, 5, True), False),
        ]
        for name, opts, cart, atapi in cases:
            cart_path, dump = d / "probe.cart", d / "mem.bin"
            cart_path.write_bytes(cart)
            if dump.exists():
                dump.unlink()
            r = run([args.binary, args.rom, *opts, "--no-disk", "--cart", cart_path, "--frames", "40",
                     "--dump-at", "39", f"{BASE:x}", str(DUMP), dump])
            if r.returncode or not dump.exists():
                print(f"CD-ROM FAIL: {name}: headless rc={r.returncode}\n{r.stderr[-2000:]}", file=sys.stderr)
                failures += 1
                continue
            errors = judge(dump.read_bytes(), iso, witness, blocks, atapi)
            if errors:
                print(f"CD-ROM FAIL: {name}:\n  " + "\n  ".join(errors), file=sys.stderr)
                failures += 1
            else:
                print(f"CD-ROM PASS: {name} — unit attention, sense, INQUIRY, capacity, TOC (LBA, MSF), "
                      "mode page, ISO 9660 walked by the 68030 (PVD, root, witness file), sub-channel, "
                      "PREVENT/eject/load, out-of-range read"
                      + (", PACKET protocol, IDENTIFY PACKET DEVICE, DEVICE RESET" if atapi else ""), flush=True)
        # Audio CD : disque mixte (.cue), lecture jugée au dump son et au sous-canal.
        (d / "data.iso").write_bytes(iso)
        (d / "audio.bin").write_bytes(audio_track())
        cue = d / "mixed.cue"
        cue.write_text('FILE "data.iso" BINARY\n  TRACK 01 MODE1/2048\n    INDEX 01 00:00:00\n'
                       'FILE "audio.bin" BINARY\n  TRACK 02 AUDIO\n    INDEX 01 00:00:00\n')
        (d / "mono.bin").write_bytes(audio_track(in_phase=True))
        mono = d / "mono.cue"
        mono.write_text('FILE "data.iso" BINARY\n  TRACK 01 MODE1/2048\n    INDEX 01 00:00:00\n'
                        'FILE "mono.bin" BINARY\n  TRACK 02 AUDIO\n    INDEX 01 00:00:00\n')
        acmds = audio_commands(blocks)
        line_rms = SINE_AMP / 32768 / 2 ** 0.5 * 0.9
        # Le signal qui traverse le codec passe aussi par le casque LM386.
        # Rapport à la limite du banc avant cet étage, à la fréquence du test.
        rc = 2 * math.pi * SINE_HZ * 33e-9
        headphone_rms = 0.05 * math.hypot(1, rc * 10000) / math.hypot(1, rc * 25000)
        # [B] Atari Falcon030 Toolkit v1.1 (1er févr. 1993, sha256 312d19df…), Hardware.31 et .33 : nappe
        # interne à √2/3 de la pleine échelle ; prise micro de 1,77 kΩ derrière 200 kΩ, saturée à 0,1 V.
        falcon_line, falcon_mic = 2 ** 0.5 / 3, 1.77 / 201.77 / 0.1
        audio_cases = [
            ("TT SCSI target 3, line out", ["--machine", "tt", "--mem", "2m", "--scsi-cd", f"3={cue}"],
             scsi_cart(acmds, 3, False, audio_body(acmds)), False, True, line_rms),
            ("TT SCSI, audio not wired (--cd-audio off)",
             ["--machine", "tt", "--mem", "2m", "--scsi-cd", f"3={cue}", "--cd-audio", "off"],
             scsi_cart(acmds, 3, False, audio_body(acmds)), False, False, 0),
            ("Falcon ATAPI master, line out", ["--machine", "falcon", "--mem", "4m", "--ide-cd", f"0={cue}"],
             atapi_cart(acmds, 0xA0, audio_body(acmds)), True, True, line_rms * falcon_line),
            ("Falcon SCSI target 5, microphone jack through the codec ADC",
             ["--machine", "falcon", "--mem", "4m", "--scsi-cd", f"5={cue}", "--cd-audio", "mic"],
             scsi_cart(acmds, 5, True, audio_body(acmds), falcon_mic_preamble), False, True, headphone_rms * falcon_mic),
            ("Falcon ATAPI, microphone jack while the ADC listens to the PSG (TOS default)",
             ["--machine", "falcon", "--mem", "4m", "--ide-cd", f"0={cue}", "--cd-audio", "mic"],
             atapi_cart(acmds, 0xA0, audio_body(acmds), falcon_unmute_preamble), True, False, 0),
            # « Audio In » (--cd-audio audioin) : une broche mono mêlée au PSG devant le codec
            # (Machine::falconAudioIn, [B] Service Guide § 2.2.2.1) : entendue quand l'ADC
            # écoute le PSG, les deux voies du lecteur mêlées (piste en phase : voies égales).
            ("Falcon SCSI target 5, Audio In mixed with the PSG (ADC on the PSG)",
             ["--machine", "falcon", "--mem", "4m", "--scsi-cd", f"5={mono}", "--cd-audio", "audioin"],
             scsi_cart(acmds, 5, True, audio_body(acmds), falcon_unmute_preamble), False, True, headphone_rms, True),
            ("Falcon SCSI target 5, Audio In while the ADC listens to the microphone",
             ["--machine", "falcon", "--mem", "4m", "--scsi-cd", f"5={mono}", "--cd-audio", "audioin"],
             scsi_cart(acmds, 5, True, audio_body(acmds), falcon_mic_preamble), False, False, 0, True),
        ]
        for name, opts, cart, atapi, sound_on, min_rms, *mono_in in audio_cases:
            cart_path, dump, wav = d / "audio.cart", d / "mem.bin", d / "cd.wav"
            cart_path.write_bytes(cart)
            for f in (dump, wav):
                if f.exists():
                    f.unlink()
            r = run([args.binary, args.rom, *opts, "--no-disk", "--cart", cart_path, "--frames", "200",
                     "--sound-dump", wav, "--dump-at", "199", f"{BASE:x}", str(DUMP), dump])
            if r.returncode or not dump.exists() or not wav.exists():
                print(f"CD-ROM FAIL: audio, {name}: headless rc={r.returncode}\n{r.stderr[-2000:]}", file=sys.stderr)
                failures += 1
                continue
            errors = judge_audio(dump.read_bytes(), iso, blocks, atapi)
            sound_errors, measured = judge_sound(wav, sound_on, min_rms, bool(mono_in and mono_in[0]))
            errors += sound_errors
            if errors:
                print(f"CD-ROM FAIL: audio, {name}:\n  " + "\n  ".join(errors), file=sys.stderr)
                failures += 1
            else:
                print(f"CD-ROM PASS: audio, {name} — TOC, PLAY AUDIO(10), sub-channel 11h → 13h → 15h, "
                      f"data read after; sound dump: {measured}", flush=True)

        # Reprise d'état en pleine lecture audio : état relu identique (--save-state-test), puis
        # une course reprise d'un état sauvé à la trame 60 finit comme la course entière : même
        # mémoire du 68030 (nombre d'interrogations du sous-canal, statuts, dernier bloc joué) et
        # mêmes échantillons des deux canaux. Le report de fraction du premier
        # bloc se déduit de l’horloge de la machine, même après chargement.
        cart_path = d / "audio.cart"
        cart_path.write_bytes(scsi_cart(acmds, 3, False, audio_body(acmds)))
        tt = ["--machine", "tt", "--mem", "2m", "--scsi-cd", f"3={cue}", "--no-disk", "--cart", cart_path]
        r = run([args.binary, args.rom, *tt, "--frames", "30", "--save-state-test", "--state-test-when", "cdaudio"])
        verdict = next((l for l in r.stderr.splitlines() if "re-serialized state" in l), "")
        if r.returncode or "OK (identical)" not in verdict:
            print(f"CD-ROM FAIL: TT state saved while the CD plays (rc {r.returncode})\n{r.stderr[-2000:]}",
                  file=sys.stderr)
            failures += 1
        else:
            print("CD-ROM PASS: TT state saved while the CD plays reloads byte for byte", flush=True)
        whole, part, st = d / "whole.wav", d / "part.wav", d / "mid.state"
        mem_w, mem_p = d / "whole.bin", d / "part.bin"
        r1 = run([args.binary, args.rom, *tt, "--frames", "160", "--sound-dump", whole,
                  "--dump-at", "159", f"{BASE:x}", str(DUMP), mem_w])
        prefix = d / "prefix.wav"
        r2 = run([args.binary, args.rom, *tt, "--frames", "60", "--save-state", st, "--sound-dump", prefix])
        r3 = run([args.binary, args.rom, *tt, "--load-state", st, "--frames", "100", "--sound-dump", part,
                  "--dump-at", "99", f"{BASE:x}", str(DUMP), mem_p])
        if r1.returncode or r2.returncode or r3.returncode or not mem_w.exists() or not mem_p.exists():
            print(f"CD-ROM FAIL: resumed play: rc {r1.returncode}/{r2.returncode}/{r3.returncode}\n"
                  f"{(r3.stderr or r2.stderr)[-1500:]}", file=sys.stderr)
            failures += 1
        else:
            rate, wl, wr = read_wav(whole)
            rate_before, bl, br = read_wav(prefix)
            rate_after, pl, pr = read_wav(part)
            same_pcm = (rate == rate_before == rate_after == 48000 and bool(pl)
                        and wl == bl + pl and wr == br + pr)
            same_mem = mem_w.read_bytes() == mem_p.read_bytes()
            polls = struct.unpack(">I", mem_p.read_bytes()[POLLS - BASE:POLLS - BASE + 4])[0]
            if not same_mem or not same_pcm or max(map(abs, pl), default=0) <= SINE_AMP // 2:
                print(f"CD-ROM FAIL: resumed play: same memory={same_mem}, same PCM={same_pcm}, "
                      f"frames {len(wl)} vs {len(bl)} + {len(pl)}", file=sys.stderr)
                failures += 1
            else:
                print(f"CD-ROM PASS: resumed play: 68030 memory and {len(wl)} stereo frames identical "
                      f"({polls} polls)", flush=True)

        # Reprise d'état en pleine commande, à l'octet (--save-state-test et --state-test-when :
        # au pas d'instruction près, dès qu'une commande IDE ou une phase de données SCSI est en
        # cours ; l'état relu puis réécrit doit être identique).
        state_cases = [
            ("ATAPI", ["--machine", "falcon", "--mem", "4m", "--ide-cd", f"0={image}"],
             atapi_cart(cmds, 0xA0), "ide"),
            ("TT SCSI", ["--machine", "tt", "--mem", "2m", "--scsi-cd", f"3={image}"],
             scsi_cart(cmds, 3, False), "scsi"),
        ]
        for name, opts, cart, when in state_cases:
            cart_path = d / "state.cart"
            cart_path.write_bytes(cart)
            r = run([args.binary, args.rom, *opts, "--no-disk", "--cart", cart_path, "--frames", "0",
                     "--save-state-test", "--state-test-when", when])
            verdict = next((l for l in r.stderr.splitlines() if "re-serialized state" in l), "")
            if r.returncode or "OK (identical)" not in verdict:
                print(f"CD-ROM FAIL: {name} state saved in mid-command (rc {r.returncode})\n{r.stderr[-2000:]}",
                      file=sys.stderr)
                failures += 1
            else:
                print(f"CD-ROM PASS: {name} state saved in mid-command reloads byte for byte", flush=True)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
