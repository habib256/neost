#!/usr/bin/env python3
"""Mire de timing pour le second témoin (Steem SSE) : la date des interruptions lue dans l'image.

Le programme (TOS, libre, sans ROM Atari) trace un repère blanc au premier et au dernier
pixel de chaque ligne d'affichage, puis bascule la couleur 0 à chaque ligne :

- lignes 0 à 99 : depuis l'interruption du Timer B en comptage d'événements (DE, `TBDR` = 1),
  rouge ;
- lignes suivantes : depuis l'interruption HBL (niveau 2), vert.

Chaque gestionnaire attend un nombre fixe de cycles, puis écrit la couleur
(`eor.w #imm,$FFFF8240.w`). La bascule tombe donc au milieu de la ligne d'affichage
suivante, à l'abri du recadrage des bordures par l'hôte. En basse résolution, un pixel
dure un cycle du 68000 : la position de la bascule, mesurée depuis le repère gauche et
remise à l'échelle par le repère droit, est une date en cycles, à une constante près.

Le processeur attend chaque interruption dans `STOP` : pas de gigue d'instruction. La
synchronisation sur l'horloge E (IACK du MFP, autovecteur de la HBL) en laisse une, que
le verdict garde : l'ensemble des positions vues sur la zone, pas leur ordre, qui dépend
de la phase de démarrage.

Grades : la mire ne prouve rien sur le silicium. Deux émulateurs d'accord donnent [D] ;
un désaccord désigne un point à instruire dans docs/STEEM_DIVERGENCES.md.
"""
from collections import Counter
from pathlib import Path
import struct

from PIL import Image

TIMER_B_LINES = 100        # lignes servies par le Timer B, avant le passage à la HBL
TIMER_B_DELAY = 20         # itérations de DBRA avant l'écriture (≈ 220 cycles) : gestionnaire < 512 cycles
HBL_DELAY = 10             # idem pour la HBL (≈ 120 cycles)
# Compteurs d'interruptions servies, derrière une signature : lus dans la RAM du cœur
# (retro_get_memory_data) quand l'image ne montre aucune bascule. Incrémentés APRÈS
# l'écriture de la couleur : les dates mesurées ne bougent pas.
MAGIC = b"NEOSTTIM"
VBL_COUNT, TB_COUNT, HBL_COUNT = 12, 16, 20            # déplacements depuis vars (a5)


class Asm:
    """Assembleur minimal : mots, étiquettes, déplacements relatifs au PC (8 et 16 bits)."""

    def __init__(self):
        self.words = []
        self.labels = {}
        self.fix16 = []      # (indice du mot de déplacement, étiquette)
        self.fix8 = []       # (indice du mot de branchement court, étiquette)

    def w(self, *words):
        self.words.extend(x & 0xFFFF for x in words)

    def label(self, name):
        self.labels[name] = 2 * len(self.words)

    def pcrel(self, opcode, name, *tail):
        """Instruction suivie d'un déplacement d16(PC) calculé depuis le mot d'extension."""
        self.w(opcode)
        self.fix16.append((len(self.words), name))
        self.w(0, *tail)

    def short(self, opcode, name):
        """Branchement court Bcc.s : déplacement depuis l'adresse qui suit l'opcode."""
        self.fix8.append((len(self.words), name))
        self.w(opcode)

    def dbra(self, reg, name):
        self.w(0x51C8 | reg)
        self.fix16.append((len(self.words), name))
        self.w(0)

    def finish(self):
        for index, name in self.fix16:
            self.words[index] = (self.labels[name] - 2 * index) & 0xFFFF
        for index, name in self.fix8:
            disp = self.labels[name] - (2 * index + 2)
            assert -128 <= disp <= 127 and disp not in (0, -1), (name, disp)
            self.words[index] = (self.words[index] & 0xFF00) | (disp & 0xFF)
        return self.words


def timing_program():
    a = Asm()
    a.w(0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F)        # Super(0)
    a.w(0x46FC, 0x2700)                                # move.w #$2700,sr
    # Écran : pixel 0 et pixel 319 de chaque ligne en couleur 1 (plan 0), le reste à 0.
    a.w(0x2078, 0x044E)                                # movea.l _v_bas_ad.w,a0
    a.w(0x323C, 199)                                   # move.w #199,d1
    a.label("row")
    a.w(0x30BC, 0x8000)                                # move.w #$8000,(a0)
    a.w(0x4268, 2, 0x4268, 4, 0x4268, 6)               # clr.w 2(a0) / 4(a0) / 6(a0)
    a.w(0x43E8, 8)                                     # lea 8(a0),a1
    a.w(0x303C, 18 * 4 - 1)                            # move.w #71,d0
    a.label("mid")
    a.w(0x4259)                                        # clr.w (a1)+
    a.dbra(0, "mid")
    a.w(0x32FC, 0x0001, 0x4259, 0x4259, 0x4259)        # move.w #1,(a1)+ ; clr.w ×3
    a.w(0x41E8, 160)                                   # lea 160(a0),a0
    a.dbra(1, "row")
    # Palette : 0 noir, 1 blanc, les autres noirs.
    a.w(0x43F8, 0x8240, 0x4259, 0x32FC, 0x0777, 0x700D)  # lea $8240.w,a1 ; clr.w (a1)+ ; #$777 ; moveq #13
    a.label("pal")
    a.w(0x4259)
    a.dbra(0, "pal")
    # MFP : seul le Timer B, fin d'interruption logicielle, timer arrêté.
    a.w(0x4238, 0xFA07, 0x4238, 0xFA09)                # clr.b IERA ; clr.b IERB
    a.w(0x11FC, 0x0001, 0xFA13)                        # move.b #1,IMRA
    a.w(0x08F8, 0x0003, 0xFA17)                        # bset #3,VR
    a.w(0x4238, 0xFA1B)                                # clr.b TBCR
    a.pcrel(0x41FA, "vbl"); a.w(0x21C8, 0x0070)        # lea vbl(pc),a0 ; move.l a0,$70.w
    a.pcrel(0x41FA, "hbl"); a.w(0x21C8, 0x0068)        # lea hbl(pc),a0 ; move.l a0,$68.w
    a.pcrel(0x41FA, "tb"); a.w(0x21C8, 0x0120)         # lea tb(pc),a0 ; move.l a0,$120.w
    a.pcrel(0x4BFA, "vars")                            # lea vars(pc),a5
    a.w(0x4215, 0x426D, 0x0002)                        # clr.b (a5) ; clr.w 2(a5)
    # Boucle : chaque interruption arrive sur STOP. Mode 0 : HBL masquée ; mode 1 : ouverte.
    a.label("loop")
    a.w(0x4A15)                                        # tst.b (a5)
    a.short(0x6600, "open")                            # bne.s open
    a.w(0x4E72, 0x2300)                                # stop #$2300
    a.short(0x6000, "loop")                            # bra.s loop
    a.label("open")
    a.w(0x4E72, 0x2100)                                # stop #$2100
    a.short(0x6000, "loop")
    # VBL : réarme le Timer B en comptage d'événements, une interruption par ligne.
    a.label("vbl")
    a.w(0x4238, 0xFA1B)                                # clr.b TBCR
    a.w(0x4215, 0x426D, 0x0002)                        # clr.b (a5) ; clr.w 2(a5)
    a.w(0x4278, 0x8240)                                # clr.w $FFFF8240.w
    a.w(0x11FC, 0x0001, 0xFA21)                        # move.b #1,TBDR
    a.w(0x11FC, 0x0008, 0xFA1B)                        # move.b #8,TBCR
    a.w(0x08F8, 0x0000, 0xFA07)                        # bset #0,IERA
    a.w(0x52AD, VBL_COUNT)                             # addq.l #1,VBL_COUNT(a5)
    a.w(0x4E73)                                        # rte
    # Timer B : attente fixe, bascule du rouge ; après TIMER_B_LINES lignes, place à la HBL.
    a.label("tb")
    a.w(0x3F00, 0x7000 | TIMER_B_DELAY)                # move.w d0,-(sp) ; moveq #n,d0
    a.label("tbwait")
    a.dbra(0, "tbwait")
    a.w(0x0A78, 0x0700, 0x8240)                        # eor.w #$700,$FFFF8240.w
    a.w(0x52AD, TB_COUNT)                              # addq.l #1,TB_COUNT(a5), après l'écriture
    a.w(0x526D, 0x0002)                                # addq.w #1,2(a5)
    a.w(0x0C6D, TIMER_B_LINES, 0x0002)                 # cmpi.w #n,2(a5)
    a.short(0x6600, "tbout")                           # bne.s tbout
    a.w(0x4238, 0xFA1B)                                # clr.b TBCR
    a.w(0x08B8, 0x0000, 0xFA07)                        # bclr #0,IERA
    a.w(0x50D5)                                        # st (a5)
    a.label("tbout")
    a.w(0x301F)                                        # move.w (sp)+,d0
    a.w(0x11FC, 0x00FE, 0xFA0F)                        # move.b #$FE,ISRA
    a.w(0x4E73)                                        # rte
    # HBL : en mode 1 seulement, attente fixe puis bascule du vert.
    a.label("hbl")
    a.w(0x4A15)                                        # tst.b (a5)
    a.short(0x6700, "hblout")                          # beq.s hblout
    a.w(0x3F00, 0x7000 | HBL_DELAY)                    # move.w d0,-(sp) ; moveq #n,d0
    a.label("hblwait")
    a.dbra(0, "hblwait")
    a.w(0x0A78, 0x0070, 0x8240)                        # eor.w #$070,$FFFF8240.w
    a.w(0x52AD, HBL_COUNT)                             # addq.l #1,HBL_COUNT(a5), après l'écriture
    a.w(0x301F)                                        # move.w (sp)+,d0
    a.label("hblout")
    a.w(0x4E73)                                        # rte
    a.label("vars")
    a.w(0, 0)                                          # mode, lignes du Timer B
    a.w(*struct.unpack(">4H", MAGIC))                  # signature, pour retrouver les compteurs
    a.w(0, 0, 0, 0, 0, 0)                              # VBL, Timer B, HBL servies (longs)
    return a.finish()


def counters(ram):
    """Compteurs du programme dans une image de la RAM (gros-boutiste), ou None.

    La signature apparaît aussi dans les copies du fichier (tampons du TOS) : garder
    l'occurrence dont les compteurs bougent, sinon la dernière."""
    ram = bytes(ram)
    found, at = [], ram.find(MAGIC)
    while at >= 0:
        vbl, tb, hbl = struct.unpack_from(">III", ram, at + len(MAGIC))
        found.append({"address": at, "vbl": vbl, "timer_b": tb, "hbl": hbl})
        at = ram.find(MAGIC, at + 1)
    if not found:
        return None
    live = [f for f in found if f["vbl"] or f["timer_b"] or f["hbl"]]
    return dict((live or found)[-1], copies=len(found))


def write_prg(path, words):
    text = b"".join(struct.pack(">H", w) for w in words)
    head = struct.pack(">HI", 0x601A, len(text)) + bytes(4 * 4) + bytes(4) + bytes(2)
    Path(path).write_bytes(head + text + bytes(4))


def _is_white(rgb):
    return min(rgb) >= 200


def signature(path):
    """Positions de bascule, en pixels ST depuis le repère gauche, par zone.

    Rend {"timer_b": [...], "hbl": [...]}, chaque liste triée et sans doublon. Une ligne
    d'affichage est reconnue à ses deux repères blancs ; la bascule est le seul changement
    de la couleur de fond entre eux. La zone se lit au canal qui change : rouge (Timer B)
    ou vert (HBL)."""
    with Image.open(path) as source:
        im = source.convert("RGB")
    width = im.width
    zones = {"timer_b": Counter(), "hbl": Counter()}
    lines = 0
    previous = None
    for y in range(im.height):
        row = [im.getpixel((x, y)) for x in range(width)]
        whites = [x for x, rgb in enumerate(row) if _is_white(rgb)]
        if len(whites) < 2:
            continue
        left = whites[0]
        right_marks = [x for x in whites if x > left + width // 4]
        if not right_marks:
            continue
        # Repère droit : début du dernier groupe blanc (un pixel ST peut couvrir 2 pixels hôte).
        right = right_marks[-1]
        while right - 1 in whites:
            right -= 1
        lead = left
        while lead + 1 in whites:
            lead += 1
        scale = (right - left) / 319.0
        if scale < 0.5:
            continue
        # Identité de la ligne : la même ligne de l'hôte doublée ne compte qu'une fois.
        changes = []
        for x in range(lead + 1, right):
            a, b = row[x - 1], row[x]
            if a != b and not _is_white(a) and not _is_white(b):
                changes.append((x, a, b))
        if not changes:
            continue
        x, a, b = changes[0]
        if len(changes) > 1 and changes[-1][0] - x > scale * 1.5:
            continue                          # deux bascules : ligne incohérente, écartée
        key = (round((x - left) / scale), a, b)
        if key == previous:
            continue
        previous = key
        lines += 1
        zone = "timer_b" if abs(a[0] - b[0]) > abs(a[1] - b[1]) else "hbl"
        zones[zone][key[0]] += 1
    if lines < 40:
        raise ValueError(f"{path}: {lines} lines with a colour switch")
    # Une date vue moins de trois fois est une ligne de passage (première HBL servie au
    # retour du gestionnaire du Timer B, pas depuis STOP) : hors du verdict.
    return {k: sorted(x for x, n in v.items() if n >= 3) for k, v in zones.items()}


def compare(left, right):
    """Rend la liste des écarts (texte), vide si les deux images donnent les mêmes dates."""
    a, b = signature(left), signature(right)
    out = []
    for zone in ("timer_b", "hbl"):
        print(f"{zone}: {Path(left).name} {a[zone]} | {Path(right).name} {b[zone]}")
        if not a[zone] or not b[zone]:
            out.append(f"{zone}: no switch seen ({a[zone]} vs {b[zone]})")
        elif a[zone] != b[zone]:
            out.append(f"{zone}: {a[zone]} vs {b[zone]}")
    return out
