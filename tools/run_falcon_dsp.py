#!/usr/bin/env python3
"""Falcon030 : un programme AUTO charge un programme dans le DSP56001 par le XBIOS de TOS 4.04.

Le programme 68030 (A:\\AUTO\\DSPTEST.PRG, disquette FAT12 générée) appelle Dsp_Lock,
Dsp_ExecBoot (reset du DSP par le PSG, chargement par la ROM de bootstrap du DSP56001),
puis Dsp_BlkUnpacked pour envoyer trois mots et en relire trois. Le programme DSP rend
2x + 1 pour chaque mot x. Le programme 68030 recopie le résultat de Dsp_Lock et les trois
mots relus à $200004 et pose « DSP! » à $200000 ; la mémoire est relue en fin de course.

Second cas (DSPLOAD.PRG, détaillé plus bas) : Dsp_LoadProg et Dsp_LodToBinary sur des
fichiers .LOD, Dsp_ExecProg, Dsp_SetVectors (receveur puis émetteur, sous charge),
Dsp_IOStream et Dsp_BlkHandShake, chaque résultat jugé contre la valeur calculée.

Troisième cas (DSPSTRM.PRG) : Dsp_InStream et Dsp_OutStream, chacun seul, sous interruptions.
Quatrième cas (DSPMISC.PRG) : les appels restants, Dsp_GetWordSize, Dsp_GetProgAbility,
Dsp_Hf0 à Dsp_Hf3, Dsp_HStat, Dsp_TriggerHC, Dsp_BlkWords, Dsp_BlkBytes, Dsp_DoBlock et
Dsp_MultBlocks (détail plus bas).
Cinquième cas (DSPBURST.PRG) : rafales sans poignée de main sur le port hôte, vers la ROM de
bootstrap puis vers une boucle DSP de 26 Tc (détail plus bas) ; sans TOS 4.04, il tourne seul
sous l'EmuTOS 512 Kio.
`--case N` (répétable) ne lance que les cas choisis.

Sources des appels : [B] Atari Falcon030 Toolkit Developer Documentation v1.1
(1993-02-01), DSP.5-DSP.16 (opcodes 98, 104, 105, 110). Encodage du programme DSP :
[B] DSP56000/DSP56001 User's Manual (Motorola 1990), annexe A ; vérifié par le
désassembleur de NeoST et par le cœur nu (2x + 1 : $000005 → $00000B).
"""
import argparse
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from run_libretro import write_floppy

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")

# P:0 du DSP (chargé par la ROM de bootstrap) :
#   move #1,x0 ; jclr #0,x:$ffe9,* ; move x:$ffeb,a ; asl a ; add x0,a ;
#   jclr #1,x:$ffe9,* ; move a1,x:$ffeb ; jmp 2
DSP_CODE = [0x44F400, 0x000001, 0x0AA980, 0x000002, 0x56F000, 0x00FFEB, 0x200032, 0x200040,
            0x0AA981, 0x000008, 0x547000, 0x00FFEB, 0x0C0002]
INPUTS = [0x000005, 0x123456, 0x400000]
EXPECTED = [(2 * x + 1) & 0xFFFFFF for x in INPUTS]
MARKER = 0x200000


def assemble():
    """Texte du PRG (mots 68000), adresses PC-relatives résolues ici."""
    code = []          # (mots, étiquette à résoudre ou None, position du déplacement)
    labels = {}
    fix = []           # (index du mot de déplacement, étiquette)

    def emit(*words):
        code.extend(words)

    def pcrel(opword, label):
        # Instruction + déplacement 16 bits relatif à l'adresse du mot de déplacement.
        emit(opword)
        fix.append((len(code), label))
        emit(0)

    def xbios(opcode, stack):
        emit(0x3F3C, opcode, 0x4E4E)                 # move.w #op,-(sp) ; trap #14
        if stack + 2 <= 8:
            emit(0x508F | ((stack + 2) & 7) << 9)     # addq.l #n,sp
        else:
            emit(0x4FEF, stack + 2)                   # lea n(sp),sp

    pcrel(0x47FA, "result")                           # lea result(pc),a3
    xbios(104, 0)                                     # Dsp_Lock()
    emit(0x2680)                                      # move.l d0,(a3)
    emit(0x3F3C, 0x1234)                              # ability
    emit(0x2F3C, 0, len(DSP_CODE))                    # codesize
    pcrel(0x487A, "dspcode")                          # pea dspcode(pc)
    xbios(110, 10)                                    # Dsp_ExecBoot(code, size, ability)
    emit(0x2F3C, 0, len(INPUTS))                      # size_out
    pcrel(0x487A, "outbuf")                           # pea outbuf(pc)
    emit(0x2F3C, 0, len(INPUTS))                      # size_in
    pcrel(0x487A, "inbuf")                            # pea inbuf(pc)
    xbios(98, 16)                                     # Dsp_BlkUnpacked(in, n, out, n)
    emit(0x43F9, (MARKER + 4) >> 16, (MARKER + 4) & 0xFFFF)   # lea MARKER+4,a1
    emit(0x22D3)                                      # move.l (a3),(a1)+
    pcrel(0x41FA, "outbuf")                           # lea outbuf(pc),a0
    emit(*([0x22D8] * len(INPUTS)))                   # move.l (a0)+,(a1)+
    emit(0x23FC, 0x4453, 0x5021, MARKER >> 16, MARKER & 0xFFFF)   # move.l #'DSP!',MARKER
    xbios(105, 0)                                     # Dsp_Unlock()
    emit(0x4267, 0x4E41)                              # Pterm0
    labels["result"] = len(code); emit(0, 0)
    labels["inbuf"] = len(code)
    for x in INPUTS:
        emit(x >> 16, x & 0xFFFF)
    labels["outbuf"] = len(code); emit(*([0] * 2 * len(INPUTS)))
    labels["dspcode"] = len(code)
    raw = b"".join(w.to_bytes(3, "big") for w in DSP_CODE)
    raw += bytes(len(raw) & 1)
    code.extend(int.from_bytes(raw[i:i + 2], "big") for i in range(0, len(raw), 2))
    for at, label in fix:
        code[at] = (labels[label] - at) * 2 & 0xFFFF
    return code


# =============================================================================================
#  Cas 2 : chargeur de programmes et flux de TOS 4.04, interruptions hôte sous charge
# =============================================================================================
# Un second programme AUTO (DSPLOAD.PRG) passe par les appels XBIOS d'un vrai programme :
#   1. Dsp_Lock, Dsp_Available, Dsp_Reserve ;
#   2. Dsp_LoadProg(« A:\\P1.LOD ») : TOS lit le fichier .LOD ASCII, le convertit et le lance ;
#      Dsp_BlkUnpacked l'éprouve (3x + 7) ;
#   3. Dsp_LodToBinary(« A:\\P2.LOD ») puis Dsp_ExecProg ; Dsp_BlkUnpacked (x XOR $5A5A5A) ;
#   4. Dsp_SetVectors(receveur, 0) : le DSP émet N3 mots aussi vite que l'hôte les prend
#      (5 + k × $010203), puis s'arrête ; chaque mot arrive par l'interruption hôte de TOS au receveur ;
#   5. Dsp_SetVectors(0, émetteur) : l'émetteur rend N4 mots puis 0 ; le DSP les additionne
#      (DO #N4) et rend la somme, relue par Dsp_BlkUnpacked ;
#   6. Dsp_IOStream : 64 blocs de 2 mots entrants, 1 sortant (x + y), par interruptions ;
#   7. Dsp_BlkHandShake sur P1 rechargé (mots de 3 octets) ;
#   8. Dsp_Unlock, témoin « DSPL ».
# Sources : [B] Falcon030 Toolkit Developer Documentation v1.1 (1993-02-01), DSP.1-DSP.16
# (opcodes 96-113, 126 ; format .LOD de Motorola, programmes en P:$40 derrière la table des
# vecteurs, « the low 64 words of Y memory are used for interrupt vectors ») ; [B] DSP56000
# UM 1990 annexe A (encodages, mêmes formes que tests/dsp56001_logic.cpp). [F] Le
# receveur lit son mot en 4(sp) (convention C de Dsp_SetVectors, « void (*receiver)() » sans
# argument dans la DevDoc) ; le cas le vérifie sur les valeurs reçues.
RES = 0x200000                    # résultats (voir check_load)
PTR3, TXPTR, TXEND = 0x20F000, 0x20F004, 0x20F008
BUF3, BUF5, BUFB, BUFL = 0x210000, 0x220000, 0x230000, 0x238000
N3, N4, N5 = 1000, 500, 64
IN1 = [0x000005, 0x123456, 0x7FFFFF, 0xFFFFFF]
IN2 = [0x000000, 0x5A5A5A, 0x0F0F0F, 0xA5A5A5]
TX4 = [(k * 0x00B3C5 + 0x31) & 0xFFFFFF for k in range(N4)]
IN5 = [(k * 0x012345 + 7) & 0xFFFFFF for k in range(2 * N5)]
IN6 = [0x000001, 0x0ABCDE, 0x555555, 0xFFFFF0]


class M68:
    """Assembleur 68030 minimal : mots 16 bits, étiquettes, déplacements 16 bits relatifs au
    mot d'extension (pea/lea d16(pc), Bcc.W, DBcc)."""

    def __init__(self):
        self.w, self.labels, self.fix = [], {}, []

    def emit(self, *ws):
        self.w.extend(ws)

    def l(self, v):
        self.emit((v >> 16) & 0xFFFF, v & 0xFFFF)

    def label(self, name):
        self.labels[name] = len(self.w)

    def rel(self, op, label):
        self.emit(op)
        self.fix.append((len(self.w), label))
        self.emit(0)

    def xbios(self, op, stack):
        self.emit(0x3F3C, op, 0x4E4E)                       # move.w #op,-(sp) ; trap #14
        if stack + 2 <= 8:
            self.emit(0x508F | ((stack + 2) & 7) << 9)        # addq.l #n,sp
        else:
            self.emit(0x4FEF, stack + 2)                      # lea n(sp),sp

    def push_l(self, v):
        self.emit(0x2F3C); self.l(v)                          # move.l #v,-(sp)

    def words(self):
        out = list(self.w)
        for at, lab in self.fix:
            out[at] = (2 * (self.labels[lab] - at)) & 0xFFFF
        return out


class D56:
    """Assembleur DSP56001 minimal à étiquettes (programme en P:$40)."""
    X0, A, B, A1, B1 = 0x04, 0x0E, 0x0F, 0x0C, 0x0D
    TFR_A_B, ASL_A, ADD_B_A, ADD_X0_A, EOR_X0_A, CLR_A, NEG_B = 0x09, 0x32, 0x10, 0x40, 0x43, 0x13, 0x3E

    def __init__(self, org=0x40):
        self.org, self.w, self.labels, self.fix = org, [], {}, []

    def here(self):
        return self.org + len(self.w)

    def label(self, name):
        self.labels[name] = self.here()

    def _target(self, t):
        if isinstance(t, str):
            self.fix.append((len(self.w), t))
            return 0
        return t

    def movei(self, reg, v):          # move #v,reg
        self.w += [0x400000 | ((reg >> 3) & 3) << 20 | (reg & 7) << 16 | 0xC000 | 0x3400, v & 0xFFFFFF]

    def from_hrx(self, reg):          # move x:$ffeb,reg
        self.w += [0x400000 | ((reg >> 3) & 3) << 20 | (reg & 7) << 16 | 0xC000 | 0x3000, 0xFFEB]

    def to_htx(self, reg):            # move reg,x:$ffeb
        self.w += [0x400000 | ((reg >> 3) & 3) << 20 | (reg & 7) << 16 | 0x4000 | 0x3000, 0xFFEB]

    def wait(self, bit):              # jclr #bit,x:$ffe9,* (HSR : 0 = HRDF, 1 = HTDE)
        at = self.here()
        self.w += [0x0A8080 | (0xFFE9 & 0x3F) << 8 | bit, at]

    def alu(self, op):
        self.w.append(0x200000 | op)

    def movep_imm(self, pp, v):       # movep #v,x:$ffc0+pp
        self.w += [0x084080 | 0x8000 | 0x34 << 8 | (pp & 0x3F), v & 0xFFFFFF]

    def movep_to(self, reg, pp):      # movep reg,x:$ffc0+pp
        self.w.append(0x084000 | 0x8000 | (reg & 0x3F) << 8 | (pp & 0x3F))

    def wait_pp(self, pp, bit):       # jclr #bit,x:$ffc0+pp,*
        at = self.here()
        self.w += [0x0A8080 | (pp & 0x3F) << 8 | bit, at]

    def jmp(self, t):
        self.w.append(0x0C0000)
        at = len(self.w) - 1
        if isinstance(t, str):
            self.fix.append((at, t, "jmp"))
        else:
            self.w[at] |= t & 0xFFF

    def do(self, n, last):            # do #n,last (adresse de la dernière instruction)
        self.w.append(0x060080 | (n & 0xFF) << 8 | (n >> 8) & 15)
        self.w.append(0)
        self.fix.append((len(self.w) - 1, last, "abs"))

    def code(self):
        out = list(self.w)
        for at, lab, *kind in self.fix:
            if kind and kind[0] == "jmp":
                out[at] |= self.labels[lab] & 0xFFF
            else:
                out[at] = self.labels[lab]
        return out


def lod(name, code, extra=None):
    """Fichier .LOD (ASCII de Motorola) : P:0 = jmp $40, le programme en P:$40 ; `extra` :
    {adresse P: mots} en sections _DATA de plus (vecteurs de commandes hôte)."""
    lines = [f"_START {name} 0000 0000 0000 NEOST", "", "_DATA P 0000", "0C0040"]
    for at, words in sorted((extra or {}).items()):
        lines.append(f"_DATA P {at:04X}")
        lines.append(" ".join(f"{w:06X}" for w in words))
    lines.append("_DATA P 0040")
    for i in range(0, len(code), 8):
        lines.append(" ".join(f"{w:06X}" for w in code[i:i + 8]))
    lines.append("_END 0000")
    return ("\r\n".join(lines) + "\r\n").encode("ascii")


def dsp_p1():                         # 3x + 7
    d = D56()
    d.movei(d.X0, 7)
    d.label("loop"); d.wait(0); d.from_hrx(d.A)
    d.alu(d.TFR_A_B); d.alu(d.ASL_A); d.alu(d.ADD_B_A); d.alu(d.ADD_X0_A)
    d.wait(1); d.to_htx(d.A1); d.jmp("loop")
    return d.code()


def dsp_p2():                         # x XOR $5A5A5A
    d = D56()
    d.movei(d.X0, 0x5A5A5A)
    d.label("loop"); d.wait(0); d.from_hrx(d.A); d.alu(d.EOR_X0_A)
    d.wait(1); d.to_htx(d.A1); d.jmp("loop")
    return d.code()


def dsp_p3():                         # émet N3 mots 5 + k × $010203, puis s'arrête
    # Le flux doit finir de lui-même : tant que le DSP a un mot prêt, l'interruption hôte de
    # niveau 6 revient dès le RTE et le programme principal ne reprend jamais la main pour
    # appeler Dsp_RemoveInterrupts (vu au banc : le receveur écrivait jusqu'au bout de la RAM).
    d = D56()
    d.movei(d.X0, 0x010203); d.movei(d.A, 5)
    d.do(N3, "last")
    d.wait(1); d.to_htx(d.A1)
    d.label("last"); d.alu(d.ADD_X0_A)
    d.label("end"); d.jmp("end")
    return d.code()


def dsp_p4():                         # somme de N4 mots, rendue à la fin
    d = D56()
    d.alu(d.CLR_A)
    d.do(N4, "last")
    d.wait(0); d.from_hrx(d.X0)
    d.label("last"); d.alu(d.ADD_X0_A)
    d.wait(1); d.to_htx(d.A1)
    d.label("end"); d.jmp("end")
    return d.code()


def dsp_p5():                         # x + y par paires
    d = D56()
    d.label("loop"); d.wait(0); d.from_hrx(d.A); d.wait(0); d.from_hrx(d.X0)
    d.alu(d.ADD_X0_A); d.wait(1); d.to_htx(d.A1); d.jmp("loop")
    return d.code()


def expected_p1(x):
    return (3 * x + 7) & 0xFFFFFF


def m68_prologue(m, text_bytes):
    """Début d'un programme qui charge du code DSP par TOS. TOS donne toute la mémoire libre au
    programme lancé : Dsp_LoadProg et Dsp_LodToBinary font un Malloc de la taille du
    fichier, qui échoue tant que le programme n'a pas rendu le reste par Mshrink ([C] TOS
    4.04 : Fsfirst puis Malloc, trace à $E05D8C). D'où une pile propre (m68_epilogue) et
    Mshrink(page de base, $100 + texte) ; `text_bytes` vient d'une première passe. Puis
    Super(0) et a3 = RES."""
    m.emit(0x206F, 4)                                 # movea.l 4(sp),a0 (page de base)
    m.rel(0x4FFA, "stack_top")                        # lea stack_top(pc),sp
    m.push_l(0x100 + text_bytes); m.emit(0x2F08, 0x4267)   # taille ; base ; move.w #0
    m.emit(0x3F3C, 0x4A, 0x4E41, 0x4FEF, 12)          # Mshrink
    m.emit(0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F)    # Super(0)
    m.emit(0x267C); m.l(RES)                          # movea.l #RES,a3


def m68_exec_lod(m, name_label, size_at):
    """size = Dsp_LodToBinary(nom, BUFB) → size_at(a3) ; Dsp_ExecProg(BUFB, size, ability)."""
    m.push_l(BUFB); m.rel(0x487A, name_label)
    m.xbios(111, 8); m.emit(0x2740, size_at)
    m.xbios(113, 0)                                   # Dsp_RequestUniqueAbility
    m.emit(0x3F00)                                    # move.w d0,-(sp)
    m.emit(0x2F2B, size_at); m.push_l(BUFB)
    m.xbios(109, 10)


def m68_wait_until(m, cond, label):
    """Boucle d'attente bornée à 200 trames (_frclock $466) ; cond() émet le test et un
    Bcc.W vers `label` quand c'est fini."""
    m.emit(0x2E38, 0x0466)                            # move.l $466.w,d7
    top = f"{label}_top"
    m.label(top)
    cond()
    m.emit(0x2038, 0x0466, 0x9087)                    # move.l $466.w,d0 ; sub.l d7,d0
    m.emit(0x0C80); m.l(200)                          # cmpi.l #200,d0
    m.rel(0x6500, top)                                # bcs.w top
    m.label(label)


def m68_name(m, label, text):
    m.label(label)
    raw = text.encode("ascii") + b"\0"
    raw += bytes(len(raw) & 1)
    m.emit(*(int.from_bytes(raw[i:i + 2], "big") for i in range(0, len(raw), 2)))


def m68_epilogue(m):
    """Pile du programme (2 Kio), à la fin du texte ; rend les mots."""
    m.emit(*([0] * 1024))
    m.label("stack_top")
    return m.words()


def program_load(text_bytes=0):
    """Texte du PRG DSPLOAD (cf. en-tête du cas 2)."""
    m = M68()
    m68_prologue(m, text_bytes)
    m.xbios(104, 0); m.emit(0x2740, 4)                # Dsp_Lock → 4(a3)
    m.emit(0x486B, 12, 0x486B, 8)                     # pea 12(a3) ; pea 8(a3)
    m.xbios(106, 8)                                   # Dsp_Available(&x, &y)
    m.emit(0x2F2B, 12, 0x2F2B, 8)                     # move.l 12(a3),-(sp) ; move.l 8(a3),-(sp)
    m.xbios(107, 8)                                   # Dsp_Reserve(x, y)

    def exec_lod(name_label, size_at):
        m68_exec_lod(m, name_label, size_at)

    def unpacked(in_label, n_in, out_at, n_out):
        m.push_l(n_out); m.emit(0x486B, out_at)       # size_out ; pea out(a3)
        m.push_l(n_in)
        if in_label:
            m.rel(0x487A, in_label)
        else:
            m.emit(0x42A7)                            # clr.l -(sp)
        m.xbios(98, 16)

    def wait_until(cond, label):
        m68_wait_until(m, cond, label)

    # 2. Dsp_LoadProg(P1) puis 3x + 7.
    m.push_l(BUFL); m.xbios(113, 0); m.emit(0x3F00); m.rel(0x487A, "n1")
    m.xbios(108, 10); m.emit(0x2740, 16)
    unpacked("in1", len(IN1), 20, len(IN1))
    # 3. Dsp_LodToBinary(P2) + Dsp_ExecProg, x XOR $5A5A5A.
    exec_lod("n2", 36)
    unpacked("in2", len(IN2), 40, len(IN2))
    # 4. Receveur : N3 mots.
    exec_lod("n3", 100)
    m.emit(0x23FC); m.l(BUF3); m.l(PTR3)              # move.l #BUF3,PTR3
    m.emit(0x42A7); m.rel(0x487A, "receiver")         # transmitter = 0 ; pea receiver(pc)
    m.xbios(126, 8)                                   # Dsp_SetVectors
    def cond3():
        m.emit(0x2079); m.l(PTR3)                     # movea.l PTR3,a0
        m.emit(0xB1FC); m.l(BUF3 + 4 * N3)            # cmpa.l #fin,a0
        m.rel(0x6400, "done3")                        # bcc.w done3
    wait_until(cond3, "done3")
    m.emit(0x3F3C, 1); m.xbios(102, 2)                # Dsp_RemoveInterrupts(1)
    m.emit(0x2039); m.l(PTR3)                         # move.l PTR3,d0
    m.emit(0x0480); m.l(BUF3)                         # subi.l #BUF3,d0
    m.emit(0xE488, 0x2740, 56)                        # lsr.l #2,d0 ; move.l d0,56(a3)
    # 5. Émetteur : N4 mots, somme relue.
    exec_lod("n4", 104)
    m.rel(0x41FA, "tx4"); m.emit(0x23C8); m.l(TXPTR)  # lea tx4(pc),a0 ; move.l a0,TXPTR
    m.rel(0x41FA, "tx4end"); m.emit(0x23C8); m.l(TXEND)
    m.rel(0x487A, "transmitter"); m.emit(0x42A7)      # pea transmitter(pc) ; receiver = 0
    m.xbios(126, 8)
    def cond4():
        m.emit(0x2079); m.l(TXPTR)                    # movea.l TXPTR,a0
        m.emit(0xB1F9); m.l(TXEND)                    # cmpa.l TXEND,a0
        m.rel(0x6400, "done4")
    wait_until(cond4, "done4")
    m.emit(0x3F3C, 2); m.xbios(102, 2)                # Dsp_RemoveInterrupts(2)
    m.emit(0x2039); m.l(TXPTR)
    m.rel(0x41FA, "tx4"); m.emit(0x9088)              # lea tx4(pc),a0 ; sub.l a0,d0
    m.emit(0xE488, 0x2740, 60)                        # lsr.l #2,d0 ; move.l d0,60(a3)
    unpacked(None, 0, 64, 1)
    # 6. Dsp_IOStream : N5 blocs (2 mots → 1).
    exec_lod("n5", 108)
    m.emit(0x42AB, 68)                                # clr.l 68(a3)
    m.emit(0x486B, 68); m.push_l(N5); m.push_l(1); m.push_l(2); m.push_l(BUF5)
    m.rel(0x487A, "in5")
    m.xbios(101, 24)
    def cond5():
        m.emit(0x0CAB); m.l(N5); m.emit(68)           # cmpi.l #N5,68(a3)
        m.rel(0x6700, "done5")                        # beq.w done5
    wait_until(cond5, "done5")
    m.emit(0x3F3C, 3); m.xbios(102, 2)                # Dsp_RemoveInterrupts(3)
    # 7. Dsp_BlkHandShake sur P1 rechargé.
    exec_lod("n1", 72)
    m.push_l(len(IN6)); m.emit(0x486B, 76); m.push_l(len(IN6)); m.rel(0x487A, "in6")
    m.xbios(97, 16)
    # 8. Fin.
    m.xbios(105, 0)                                   # Dsp_Unlock
    m.emit(0x26BC, 0x4453, 0x504C)                    # move.l #'DSPL',(a3)
    m.label("halt"); m.rel(0x6000, "halt")            # bra.w * (le DSP reste observable)

    # Receveur(long mot) : range le mot à *PTR3++.
    m.label("receiver")
    m.emit(0x48E7, 0x8080)                            # movem.l d0/a0,-(sp)
    m.emit(0x2079); m.l(PTR3)                         # movea.l PTR3,a0
    m.emit(0x20EF, 12)                                # move.l 12(sp),(a0)+
    m.emit(0x23C8); m.l(PTR3)                         # move.l a0,PTR3
    m.emit(0x4CDF, 0x0101, 0x4E75)                    # movem.l (sp)+,d0/a0 ; rts
    # Émetteur() : rend *TXPTR++ | $01000000 ; à court de données, coupe TREQ et rend 0.
    # [C] TOS 4.04, gestionnaire hôte à $E05520 (trace du banc) : quand l'émetteur rend 0,
    # il ne coupe pas l'interruption ; TXDE reste posé, l'interruption revient dès le RTE et
    # le programme principal n'appelle jamais Dsp_RemoveInterrupts. L'émetteur coupe donc
    # lui-même TREQ, bit 1 de l'ICR ([B] DSP56000 UM 1990 § 10.2.2, interface hôte).
    m.label("transmitter")
    m.emit(0x2F08)                                    # move.l a0,-(sp)
    m.emit(0x7000)                                    # moveq #0,d0
    m.emit(0x2079); m.l(TXPTR)
    m.emit(0xB1F9); m.l(TXEND)
    m.rel(0x6400, "tx_out")
    m.emit(0x2018, 0x0080, 0x0100, 0x0000)            # move.l (a0)+,d0 ; ori.l #$01000000,d0
    m.emit(0x23C8); m.l(TXPTR)
    m.rel(0x6000, "tx_ret")
    m.label("tx_out")
    m.emit(0x08B8, 0x0001, 0xA200)                    # bclr #1,$FFFFA200.w (TREQ)
    m.label("tx_ret")
    m.emit(0x205F, 0x4E75)                            # movea.l (sp)+,a0 ; rts

    def data_longs(label, values):
        m.label(label)
        for v in values:
            m.l(v)

    def data_packed(label, values):
        m.label(label)
        raw = b"".join(v.to_bytes(3, "big") for v in values)
        raw += bytes(len(raw) & 1)
        m.emit(*(int.from_bytes(raw[i:i + 2], "big") for i in range(0, len(raw), 2)))

    data_longs("in1", IN1)
    data_longs("in2", IN2)
    data_longs("tx4", TX4)
    m.label("tx4end")
    data_packed("in5", IN5)
    data_packed("in6", IN6)
    for i in range(1, 6):
        m68_name(m, f"n{i}", f"A:\\P{i}.LOD")
    words = m68_epilogue(m)
    return words if text_bytes == 2 * len(words) else program_load(2 * len(words))


def check_load(dump):
    """`dump` : mémoire de RES à BUF5 + 3 × N5 ; rend la liste des écarts."""
    res = dump[:0x80]
    buf3 = dump[BUF3 - RES:BUF3 - RES + 4 * N3]
    buf5 = dump[BUF5 - RES:BUF5 - RES + 3 * N5]
    L = lambda off: struct.unpack_from(">I", res, off)[0]
    errs = []
    if res[:4] != b"DSPL":
        errs.append(f"AUTO program did not finish (marker {res[:4]!r})")
    if L(4) & 0xFFFF:
        errs.append(f"Dsp_Lock returned ${L(4):08x}")
    if L(16) & 0xFFFF:
        errs.append(f"Dsp_LoadProg returned {L(16) & 0xFFFF:#x}")
    got1 = [L(20 + 4 * i) & 0xFFFFFF for i in range(len(IN1))]
    if got1 != [expected_p1(x) for x in IN1]:
        errs.append("LoadProg 3x+7: " + " ".join(f"${v:06x}" for v in got1))
    got2 = [L(40 + 4 * i) & 0xFFFFFF for i in range(len(IN2))]
    if got2 != [x ^ 0x5A5A5A for x in IN2]:
        errs.append(f"LodToBinary ({L(36)} words) + ExecProg xor: " + " ".join(f"${v:06x}" for v in got2))
    n3 = L(56)
    want3 = [(5 + k * 0x010203) & 0xFFFFFF for k in range(N3)]
    got3 = [struct.unpack_from(">I", buf3, 4 * k)[0] & 0xFFFFFF for k in range(N3)]
    if n3 != N3 or got3 != want3:
        bad = next((k for k in range(N3) if got3[k] != want3[k]), None)
        errs.append(f"SetVectors receiver: {n3}/{N3} words, first mismatch at {bad}")
    if L(60) != N4:
        errs.append(f"SetVectors transmitter: {L(60)}/{N4} words taken")
    if L(64) & 0xFFFFFF != sum(TX4) & 0xFFFFFF:
        errs.append(f"transmitted sum ${L(64) & 0xFFFFFF:06x}, expected ${sum(TX4) & 0xFFFFFF:06x}")
    want5 = [(IN5[2 * k] + IN5[2 * k + 1]) & 0xFFFFFF for k in range(N5)]
    got5 = [int.from_bytes(buf5[3 * k:3 * k + 3], "big") for k in range(N5)]
    if L(68) != N5 or got5 != want5:
        bad = next((k for k in range(N5) if got5[k] != want5[k]), None)
        errs.append(f"IOStream: {L(68)}/{N5} blocks, first mismatch at {bad}")
    got6 = [int.from_bytes(res[76 + 3 * i:79 + 3 * i], "big") for i in range(len(IN6))]
    if got6 != [expected_p1(x) for x in IN6]:
        errs.append("BlkHandShake: " + " ".join(f"${v:06x}" for v in got6))
    return errs

# =============================================================================================
#  Cas 3 : Dsp_InStream et Dsp_OutStream seuls
# =============================================================================================
# Un troisième programme AUTO (DSPSTRM.PRG) éprouve les deux flux à sens unique, chacun seul :
#   1. Dsp_LodToBinary + Dsp_ExecProg (P6) : le DSP additionne NI = BI × NBI mots, puis rend
#      la somme ; Dsp_InStream(in7, BI, NBI, &done) les envoie par l'interruption hôte « prêt à
#      recevoir » ; l'appelant attend done = NBI, relit l'ICR ($FFA200) et la somme ;
#   2. Dsp_LodToBinary + Dsp_ExecProg (P7) : le DSP émet NO = BO × NBO mots (start + k × inc)
#      puis s'arrête ; Dsp_OutStream(BUFO, BO, NBO, &done) les range ; même attente, même ICR.
# [B] Falcon030 Toolkit Developer Documentation v1.1 (1993-02-01), DSP.8-DSP.9 (opcodes 99,
# 100) : « block_size DSP words will be transmitted [...] at each interrupt », « At that time
# the interrupt routine will tell the DSP to stop sending ready to receive interrupts » ; les
# tampons sont des « char * » : mots DSP de 3 octets (Dsp_GetWordSize = 3, DSP.6), comme le
# tampon de sortie de Dsp_IOStream au cas 2. Le témoin « DSPS » est posé à RES.
BI, NBI, BO, NBO = 4, 32, 3, 40
IN7 = [(k * 0x03F1D7 + 0x11) & 0xFFFFFF for k in range(BI * NBI)]
BUFO = 0x240000
OUT_START, OUT_INC = 0x000123, 0x020406


def dsp_sum(n):                       # somme de n mots reçus, rendue à la fin
    d = D56()
    d.alu(d.CLR_A)
    d.do(n, "last")
    d.wait(0); d.from_hrx(d.X0)
    d.label("last"); d.alu(d.ADD_X0_A)
    d.wait(1); d.to_htx(d.A1)
    d.label("end"); d.jmp("end")
    return d.code()


def dsp_emit(n, start, inc):          # émet n mots start + k × inc, puis s'arrête
    d = D56()
    d.movei(d.X0, inc); d.movei(d.A, start)
    d.do(n, "last")
    d.wait(1); d.to_htx(d.A1)
    d.label("last"); d.alu(d.ADD_X0_A)
    d.label("end"); d.jmp("end")
    return d.code()


def program_streams(text_bytes=0):
    """Texte du PRG DSPSTRM (cf. en-tête du cas 3)."""
    m = M68()
    m68_prologue(m, text_bytes)
    m.xbios(104, 0); m.emit(0x2740, 4)                # Dsp_Lock → 4(a3)
    # 1. Dsp_InStream.
    m68_exec_lod(m, "n6", 8)
    m.emit(0x42AB, 12)                                # clr.l 12(a3)
    m.emit(0x486B, 12); m.push_l(NBI); m.push_l(BI); m.rel(0x487A, "in7")
    m.xbios(99, 16)
    def cond_in():
        m.emit(0x0CAB); m.l(NBI); m.emit(12)          # cmpi.l #NBI,12(a3)
        m.rel(0x6700, "done_in")
    m68_wait_until(m, cond_in, "done_in")
    m.emit(0x7000, 0x1038, 0xA200, 0x2740, 16)        # moveq #0,d0 ; move.b $FFFFA200.w,d0 ; → 16(a3)
    m.push_l(1); m.emit(0x486B, 20); m.push_l(0); m.emit(0x42A7)
    m.xbios(98, 16)                                   # Dsp_BlkUnpacked(0, 0, 20(a3), 1)
    # 2. Dsp_OutStream.
    m68_exec_lod(m, "n7", 24)
    m.emit(0x42AB, 28)                                # clr.l 28(a3)
    m.emit(0x486B, 28); m.push_l(NBO); m.push_l(BO); m.push_l(BUFO)
    m.xbios(100, 16)
    def cond_out():
        m.emit(0x0CAB); m.l(NBO); m.emit(28)          # cmpi.l #NBO,28(a3)
        m.rel(0x6700, "done_out")
    m68_wait_until(m, cond_out, "done_out")
    m.emit(0x7000, 0x1038, 0xA200, 0x2740, 32)        # ICR → 32(a3)
    m.xbios(105, 0)                                   # Dsp_Unlock
    m.emit(0x26BC, 0x4453, 0x5053)                    # move.l #'DSPS',(a3)
    m.label("halt"); m.rel(0x6000, "halt")
    m.label("in7")
    raw = b"".join(v.to_bytes(3, "big") for v in IN7)
    raw += bytes(len(raw) & 1)
    m.emit(*(int.from_bytes(raw[i:i + 2], "big") for i in range(0, len(raw), 2)))
    m68_name(m, "n6", "A:\\P6.LOD")
    m68_name(m, "n7", "A:\\P7.LOD")
    words = m68_epilogue(m)
    return words if text_bytes == 2 * len(words) else program_streams(2 * len(words))


def check_streams(dump):
    """`dump` : mémoire de RES à BUFO + 3 × BO × NBO ; rend (écarts, résumé)."""
    L = lambda off: struct.unpack_from(">I", dump, off)[0]
    errs = []
    if dump[:4] != b"DSPS":
        errs.append(f"AUTO program did not finish (marker {dump[:4]!r})")
    if L(4) & 0xFFFF:
        errs.append(f"Dsp_Lock returned ${L(4):08x}")
    if L(12) != NBI:
        errs.append(f"Dsp_InStream: {L(12)}/{NBI} blocks")
    if L(20) & 0xFFFFFF != sum(IN7) & 0xFFFFFF:
        errs.append(f"Dsp_InStream sum ${L(20) & 0xFFFFFF:06x}, expected ${sum(IN7) & 0xFFFFFF:06x}")
    want = [(OUT_START + k * OUT_INC) & 0xFFFFFF for k in range(BO * NBO)]
    out = dump[BUFO - RES:BUFO - RES + 3 * BO * NBO]
    got = [int.from_bytes(out[3 * k:3 * k + 3], "big") for k in range(BO * NBO)]
    if L(28) != NBO or got != want:
        bad = next((k for k in range(len(want)) if got[k] != want[k]), None)
        errs.append(f"Dsp_OutStream: {L(28)}/{NBO} blocks, first mismatch at {bad}")
    # [B] DSP.8 : à la fin du flux, la routine « tell[s] the DSP to stop sending » ses
    # interruptions : TREQ (ICR bit 1) après InStream, RREQ (bit 0) après OutStream.
    if L(16) & 2:
        errs.append(f"ICR ${L(16) & 0xFF:02x} after Dsp_InStream: TREQ still set")
    if L(32) & 1:
        errs.append(f"ICR ${L(32) & 0xFF:02x} after Dsp_OutStream: RREQ still set")
    return errs, f"ICR ${L(16) & 0xFF:02x} / ${L(32) & 0xFF:02x}"


# =============================================================================================
#  Cas 4 : appels restants du XBIOS DSP de TOS 4.04
# =============================================================================================
# DSPMISC.PRG : Dsp_Lock, Dsp_GetWordSize (3), Dsp_LodToBinary + Dsp_RequestUniqueAbility +
# Dsp_ExecProg puis Dsp_GetProgAbility (l'aptitude donnée) ; Dsp_Hf0/Dsp_Hf1 posés puis relus,
# Dsp_Hf2/Dsp_Hf3 lus (le programme DSP recopie HF0/HF1 de HSR dans HF2/HF3 de HCR) ;
# Dsp_HStat ; deux Dsp_TriggerHC($13) (vecteur P:$26 du programme : B += 1), compte relu par
# un mot 0 ; Dsp_BlkWords (mots de 16 bits étendus en signe, rendus octets moyen et bas),
# Dsp_BlkBytes (octets non signés, rendu octet bas), Dsp_DoBlock (mots de 3 octets) et
# Dsp_MultBlocks (un bloc de longs et un de mots envoyés, un de longs et un d'octets reçus).
# Le DSP rend x + 1 pour tout mot x non nul. [B] Toolkit DSP.4-DSP.20 (opcodes 96, 103,
# 112-114, 119-125, 127) ; HCR/HSR : [B] DSP56000 UM § 10.2.2. [F] La structure dspblock
# est prise sans bourrage (int, long, long : 10 octets), l'alignement pair du 68030.
RES4 = RES
BLK = RES + 0x100                 # dspblock envoyés (2 × 10 octets), reçus en BLK + $20
ML_IN, MW_IN, ML_OUT, MB_OUT = RES + 0x140, RES + 0x144, RES + 0x150, RES + 0x154
W_IN = [0xFFFE, 0x1234, 0x7FFF]
B_IN = [0x01, 0x7F, 0xFF]
D_IN = [0x100000, 0x200000]


def dsp_misc():
    d = D56()
    Y0, X1, B1 = 0x06, 0x05, 0x0D
    d.movei(Y0, 1)
    d.alu(0x1B)                                       # clr b
    d.movep_imm(0x3F, 0x000C00)                       # IPR : port hôte au niveau 2
    d.w.append(0x00FCB8)                              # andi #$fc,mr
    d.movei(X1, 4)                                    # HCIE
    d.label("loop")
    d.w.append(0x084429)                              # movep x:$ffe9,x0 (HSR)
    d.movei(d.A, 0x18)
    d.alu(0x46)                                       # and x0,a : HF0, HF1
    d.alu(0x62)                                       # or x1,a : HCIE
    d.movep_to(d.A1, 0x28)                            # HCR : HF2, HF3
    d.w += [0x0AA980, 0]; d.fix.append((len(d.w) - 1, "loop"))   # jclr #0,x:$ffe9,loop
    d.from_hrx(d.A)
    d.alu(0x03)                                       # tst a
    d.w.append(0x0EA000); d.fix.append((len(d.w) - 1, "count", "jmp"))   # jeq count
    d.movei(d.X0, 1); d.alu(d.ADD_X0_A)
    d.wait(1); d.to_htx(d.A1); d.jmp("loop")
    d.label("count")
    d.wait(1); d.to_htx(B1); d.jmp("loop")
    return d.code()


def program_misc(text_bytes=0):
    m = M68()
    m68_prologue(m, text_bytes)
    m.xbios(104, 0); m.emit(0x2740, 4)                # Dsp_Lock → 4(a3)
    m.xbios(103, 0); m.emit(0x2740, 8)                # Dsp_GetWordSize → 8(a3)
    m.push_l(BUFB); m.rel(0x487A, "n8")
    m.xbios(111, 8); m.emit(0x2740, 12)               # Dsp_LodToBinary → 12(a3)
    m.xbios(113, 0); m.emit(0x3740, 16)               # Dsp_RequestUniqueAbility → 16(a3).w
    m.emit(0x3F2B, 16, 0x2F2B, 12); m.push_l(BUFB)
    m.xbios(109, 10)                                  # Dsp_ExecProg(BUFB, taille, aptitude)
    m.xbios(114, 0); m.emit(0x3740, 18)               # Dsp_GetProgAbility → 18(a3).w

    def delay(tag):
        m.emit(0x303C, 3000); m.label(tag); m.rel(0x51C8, tag)   # move.w #3000,d0 ; dbra

    def hf(op, flag=None, at=None):
        if flag is None:
            m.xbios(op, 0)
        else:
            m.emit(0x3F3C, flag & 0xFFFF); m.xbios(op, 2)
        if at is not None:
            m.emit(0x3740, at)                        # move.w d0,at(a3)
    hf(119, 1); hf(120, 0); delay("d1")
    hf(121, at=20); hf(122, at=22); hf(119, -1, 24); hf(120, -1, 26)
    hf(119, 0); hf(120, 1); delay("d2")
    hf(121, at=28); hf(122, at=30); hf(119, -1, 32); hf(120, -1, 34)
    hf(120, 0); delay("d3")
    m.xbios(125, 0); m.emit(0x3740, 36)               # Dsp_HStat → 36(a3).w
    for k in range(2):                                # Dsp_TriggerHC($13), deux fois
        m.emit(0x3F3C, 0x13); m.xbios(112, 2); delay(f"hc{k}")
    m.emit(0x42AB, 0x0200)                            # clr.l $200(a3) : le mot 0
    m.push_l(1); m.emit(0x486B, 40); m.push_l(1); m.emit(0x486B, 0x0200)
    m.xbios(98, 16)                                   # Dsp_BlkUnpacked([0], 1, 40(a3), 1)
    m.push_l(3); m.emit(0x486B, 44); m.push_l(3); m.rel(0x487A, "w_in")
    m.xbios(123, 16)                                  # Dsp_BlkWords → 44(a3)
    m.push_l(3); m.emit(0x486B, 52); m.push_l(3); m.rel(0x487A, "b_in")
    m.xbios(124, 16)                                  # Dsp_BlkBytes → 52(a3)
    m.push_l(2); m.emit(0x486B, 56); m.push_l(2); m.rel(0x487A, "d_in")
    m.xbios(96, 16)                                   # Dsp_DoBlock → 56(a3)
    # dspblock construits en mémoire (le PRG n'a pas de table de relogement).
    def blk(at, kind, size, addr):
        m.emit(0x33FC, kind); m.l(at)                 # move.w #kind,at
        m.emit(0x23FC); m.l(size); m.l(at + 2)        # move.l #size,at+2
        m.emit(0x23FC); m.l(addr); m.l(at + 6)        # move.l #addr,at+6
    blk(BLK, 0, 1, ML_IN); blk(BLK + 10, 1, 1, MW_IN)
    blk(BLK + 0x20, 0, 1, ML_OUT); blk(BLK + 0x2A, 2, 1, MB_OUT)
    m.emit(0x23FC); m.l(0x00ABCDEF); m.l(ML_IN)
    m.emit(0x33FC, 0x0100); m.l(MW_IN)
    m.push_l(BLK + 0x20); m.push_l(BLK); m.push_l(2); m.push_l(2)
    m.xbios(127, 16)                                  # Dsp_MultBlocks(2, 2, envoi, réception)
    m.xbios(105, 0)                                   # Dsp_Unlock
    m.emit(0x26BC, 0x4453, 0x504D)                    # move.l #'DSPM',(a3)
    m.label("halt"); m.rel(0x6000, "halt")
    m.label("w_in"); m.emit(*W_IN)
    m.label("b_in"); m.emit(B_IN[0] << 8 | B_IN[1], B_IN[2] << 8)
    m.label("d_in")
    raw = b"".join(v.to_bytes(3, "big") for v in D_IN)
    m.emit(*(int.from_bytes(raw[i:i + 2], "big") for i in range(0, len(raw), 2)))
    m68_name(m, "n8", "A:\\P8.LOD")
    words = m68_epilogue(m)
    return words if text_bytes == 2 * len(words) else program_misc(2 * len(words))


def check_misc(dump):
    L = lambda off: struct.unpack_from(">I", dump, off)[0]
    W = lambda off: struct.unpack_from(">H", dump, off)[0]
    errs = []
    if dump[:4] != b"DSPM":
        return [f"AUTO program did not finish (marker {dump[:4]!r})"], ""
    if L(4) & 0xFFFF:
        errs.append(f"Dsp_Lock returned ${L(4):08x}")
    if L(8) & 0xFFFF != 3:
        errs.append(f"Dsp_GetWordSize = {L(8) & 0xFFFF}, expected 3")
    if W(16) != W(18):
        errs.append(f"Dsp_GetProgAbility ${W(18):04x}, ability given ${W(16):04x}")
    hfs = [W(o) & 1 for o in range(20, 36, 2)]
    if hfs != [1, 0, 1, 0, 0, 1, 0, 1]:
        errs.append(f"Dsp_Hf0-3 (HF2, HF3, HF0, HF1 twice): {hfs}, expected [1, 0, 1, 0, 0, 1, 0, 1]")
    if W(36) & 0x07 != 0x06:
        errs.append(f"Dsp_HStat ISR ${W(36) & 0xFF:02x}: TXDE and TRDY expected, RXDF clear")
    if L(40) & 0xFFFFFF != 2:
        errs.append(f"Dsp_TriggerHC: {L(40) & 0xFFFFFF} host commands seen, expected 2")
    want_w = [(((x - 0x10000 if x & 0x8000 else x) + 1) & 0xFFFF) for x in W_IN]
    got_w = [W(44 + 2 * i) for i in range(3)]
    if got_w != want_w:
        errs.append(f"Dsp_BlkWords {[hex(v) for v in got_w]}, expected {[hex(v) for v in want_w]}")
    want_b = [(x + 1) & 0xFF for x in B_IN]
    if list(dump[52:55]) != want_b:
        errs.append(f"Dsp_BlkBytes {list(dump[52:55])}, expected {want_b}")
    got_d = [int.from_bytes(dump[56 + 3 * i:59 + 3 * i], "big") for i in range(2)]
    if got_d != [x + 1 for x in D_IN]:
        errs.append(f"Dsp_DoBlock {[hex(v) for v in got_d]}")
    ml = L(ML_OUT - RES) & 0xFFFFFF
    mb = dump[MB_OUT - RES]
    if ml != 0xABCDF0 or mb != 0x01:
        errs.append(f"Dsp_MultBlocks long ${ml:06x} (expected $ABCDF0), char ${mb:02x} (expected $01)")
    return errs, f"ability ${W(16):04x}, HStat ${W(36) & 0xFF:02x}"


# =============================================================================================
#  Cas 5 : rafales sans poignée de main sur le port hôte (coût d'un accès du 68030)
# =============================================================================================
# Programme AUTO DSPBURST.PRG, sans appel XBIOS (le matériel seul, comme les démos) :
#   1. Super(0), IRQ masquées, caches allumés (CACR = $3919, valeur de Warum) ;
#   2. impulsion de reset du DSP par IOA4 du PSG, puis 512 `move.l (a0)+,$ffffa204.w` SANS
#      poignée de main vers la ROM de bootstrap : le chargeur de Warum et d'Autowaschen
#      Verboten (Lazer, 1993). La ROM prend un mot toutes les 30 Tc ([B] DSP56001 UM annexe A,
#      fig. A-2 et tableaux A-6 à A-14 : JLC 4 + BSET 4 + JCLR 6 + JCLR 6 + MOVE 4 + MOVEM 6) ;
#   3. NPASS passes de NB `move.w (a2)+,(a3)` déroulés vers $FFA206, encore sans poignée de main
#      (l'émetteur d'échantillons de Warum), vers une boucle DSP de 26 Tc par mot, la cadence de
#      Warum en P:$25A8-$25B0 : jclr 6 + move 4 + 7 nop 14 + add 2. La seconde passe tourne en
#      cache ;
#   4. le DSP renvoie les 200 mots depuis sa RAM X interne ; le banc vérifie leur ordre.
# Un mot écrasé dans TX bloque la ROM de bootstrap ou la boucle DO : pas de réponse, pas de
# témoin. Avant le coût des cycles du port (Cpu68k, kDspHostBusCycle), la ROM perdait 34 mots
# sur 512 ; à 3 horloges par octet, la rafale de mots allait à 24 Tc contre 26.
RES5, NB5, NPASS5 = 0x200000, 100, 2
DATA5 = [(k * 0x01F3 + 0x41) & 0x7FFF for k in range(NB5)]


def dsp_burst():
    d = D56(org=0)
    d.movei(0x10, 0)                                      # R0 = X:$0000
    d.do(NPASS5 * NB5, "last")
    d.wait(0); d.from_hrx(d.X0)
    d.w += [0x000000] * 7
    d.label("last"); d.w.append(0x445800)                  # move x0,x:(r0)+, 2 Tc comme ADD
    d.movei(0x10, 0)
    d.do(NPASS5 * NB5, "reply")
    d.w.append(0x44D800)                                  # move x:(r0)+,x0
    d.wait(1)
    d.label("reply"); d.movep_to(d.X0, 0x2B)              # movep x0,x:$ffeb
    d.label("end"); d.jmp("end")
    code = d.code()
    return (code + [0] * 512)[:512]


def program_burst():
    m = M68()
    m.emit(0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F)        # Super(0)
    m.emit(0x46FC, 0x2700)                                # move #$2700,sr
    m.emit(0x203C); m.l(0x3919); m.emit(0x4E7B, 0x0002)   # move.l #$3919,d0 ; movec d0,cacr
    m.emit(0x11FC, 0x000E, 0x8800)                        # move.b #14,$ffff8800.w
    m.emit(0x1038, 0x8800)                                # move.b $ffff8800.w,d0
    m.emit(0x0000, 0x0010, 0x11C0, 0x8802)                # ori.b #$10,d0 ; move.b d0,$ffff8802.w
    m.emit(0x0200, 0x00EF, 0x11C0, 0x8802)                # andi.b #$ef,d0 ; move.b d0,$ffff8802.w
    m.rel(0x41FA, "boot")                                 # lea boot(pc),a0
    m.emit(0x303C, 511)                                   # move.w #511,d0
    m.label("bl"); m.emit(0x21D8, 0xA204)                 # move.l (a0)+,$ffffa204.w
    m.rel(0x51C8, "bl")                                   # dbra d0,bl
    m.emit(0x47F8, 0xA206)                                # lea $ffffa206.w,a3
    m.emit(0x4238, 0xA205)                                # clr.b $ffffa205.w (TXH = 0)
    m.emit(0x323C, NPASS5 - 1)                            # move.w #NPASS-1,d1
    m.label("pass"); m.rel(0x45FA, "data")                # lea data(pc),a2
    m.emit(*([0x369A] * NB5))                             # move.w (a2)+,(a3)
    m.rel(0x51C9, "pass")                                 # dbra d1,pass
    m.emit(0x43F9); m.l(RES5 + 4)                        # lea result,a1
    m.emit(0x303C, NPASS5 * NB5 - 1)                      # move.w #count-1,d0
    m.label("rx"); m.emit(0x0838, 0x0000, 0xA202)         # btst #0,$ffffa202.w (RXDF)
    m.rel(0x6700, "rx")                                   # beq.w rx
    m.emit(0x2438, 0xA204)                                # move.l $ffffa204.w,d2
    m.emit(0x0282); m.l(0xFFFFFF)                         # andi.l #$ffffff,d2
    m.emit(0x22C2)                                        # move.l d2,(a1)+
    m.rel(0x51C8, "rx")                                   # dbra d0,rx
    m.emit(0x23FC); m.l(0x44535042); m.l(RES5)            # move.l #'DSPB',RES5
    m.label("end"); m.rel(0x6000, "end")
    m.label("data"); m.emit(*DATA5)
    m.label("boot")
    for w in dsp_burst():
        m.l(w)                                            # un long par mot DSP : $00HHMMLL
    return m.words()


def write_prg(path, words):
    text = b"".join(w.to_bytes(2, "big") for w in words)
    head = (0x601A).to_bytes(2, "big") + len(text).to_bytes(4, "big") + bytes(4 * 5) + bytes(2)
    path.write_bytes(head + text + bytes(4))


def run_case(rom, files, frames, dump_at, dump_len, work, falcon_cpu):
    disk = work / "dsp.st"
    write_floppy(disk, files)
    dump = work / "dump.bin"
    run = subprocess.run([str(HEADLESS), str(rom), "--machine", "falcon", "--falcon-cpu", falcon_cpu, "--mem", "4m",
                          "--disk", str(disk), "--disk-ro", "--frames", str(frames),
                          "--dump-at", str(frames - 1), f"{dump_at:x}", str(dump_len), str(dump)],
                         capture_output=True, text=True, timeout=600)
    if run.returncode or "CPU halted" in run.stderr:
        print(run.stderr, file=sys.stderr)
        return None
    return dump.read_bytes()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=int, default=1500)
    parser.add_argument("--case", type=int, action="append", choices=(1, 2, 3, 4, 5),
                        help="run only these cases (default: all)")
    parser.add_argument("--falcon-cpu", choices=("68030", "dfb1"), default="68030")
    args = parser.parse_args()
    rom = ROOT / "roms" / "tos404.img"
    cases = set(args.case or (1, 2, 3, 4, 5))
    if not rom.is_file():
        # Le cas 5 n'appelle pas le XBIOS : l'EmuTOS 512 Kio versionné suffit.
        if 5 not in cases:
            print(f"SKIP: optional Atari ROM missing ({rom.name})")
            return 77
        print(f"SKIP: cases 1-4, optional Atari ROM missing ({rom.name})")
        cases = {5}
        rom = ROOT / "roms" / "etos512us.img"
    if not HEADLESS.is_file():
        print(f"Build required: {HEADLESS}", file=sys.stderr)
        return 2
    fails = 0
    with tempfile.TemporaryDirectory(prefix="neost-falcon-dsp-") as work:
        d = Path(work)
        if 1 in cases:
            prg = d / "DSPTEST.PRG"
            write_prg(prg, assemble())
            # Le programme finit vers la trame 1550 depuis les cycles de bus du 68030
            # (2026-12-04 : ST-RAM et ROM à 4 horloges, le démarrage de TOS s'allonge).
            data = run_case(rom, {"AUTO/DSPTEST.PRG": prg.read_bytes()}, max(args.frames, 2000),
                            MARKER, 20, d, args.falcon_cpu)
            if data is None:
                return 1
            magic, lock, *out = struct.unpack(">4sI3I", data)
            got = [v & 0xFFFFFF for v in out]
            if magic != b"DSP!":
                print(f"FAIL: AUTO program did not finish (marker {magic!r})", file=sys.stderr)
                fails += 1
            elif lock & 0xFFFF:
                print(f"FAIL: Dsp_Lock returned ${lock:08x}", file=sys.stderr)
                fails += 1
            elif got != EXPECTED:
                print("FAIL: DSP results " + " ".join(f"${v:06x}" for v in got)
                      + " expected " + " ".join(f"${v:06x}" for v in EXPECTED), file=sys.stderr)
                fails += 1
            else:
                print("PASS: TOS 4.04 loaded a DSP program with Dsp_ExecBoot and exchanged "
                      f"{len(INPUTS)} words with Dsp_BlkUnpacked (2x + 1)")

        if 2 in cases:
            # Cas 2 : chargeur .LOD, ExecProg, vecteurs, flux, handshake.
            prg = d / "DSPLOAD.PRG"
            write_prg(prg, program_load())
            files = {"AUTO/DSPLOAD.PRG": prg.read_bytes()}
            for i, gen in enumerate((dsp_p1, dsp_p2, dsp_p3, dsp_p4, dsp_p5), 1):
                files[f"P{i}.LOD"] = lod(f"P{i}", gen())
            # Témoin posé vers la trame 1580 (2026-12-04) : 2200 laissent de la marge.
            data = run_case(rom, files, max(args.frames, 2200), RES, BUF5 - RES + 3 * N5, d, args.falcon_cpu)
            errs = ["headless run failed"] if data is None else check_load(data)
            if errs:
                for e in errs:
                    print(f"FAIL: TOS DSP loader/streams: {e}", file=sys.stderr)
                fails += 1
            else:
                print(f"PASS: TOS 4.04 Dsp_LoadProg, Dsp_LodToBinary + Dsp_ExecProg, Dsp_SetVectors "
                      f"({N3} words received, {N4} sent), Dsp_IOStream ({N5} blocks) and "
                      "Dsp_BlkHandShake")

        if 3 in cases:
            # Cas 3 : Dsp_InStream et Dsp_OutStream seuls.
            prg = d / "DSPSTRM.PRG"
            write_prg(prg, program_streams())
            files = {"AUTO/DSPSTRM.PRG": prg.read_bytes(), "P6.LOD": lod("P6", dsp_sum(BI * NBI)),
                     "P7.LOD": lod("P7", dsp_emit(BO * NBO, OUT_START, OUT_INC))}
            # Témoin posé entre les trames 1500 et 1700 (2026-12-04) : 2200 laissent de la marge.
            data = run_case(rom, files, max(args.frames, 2200), RES, BUFO - RES + 3 * BO * NBO, d, args.falcon_cpu)
            errs, info = (["headless run failed"], "") if data is None else check_streams(data)
            if errs:
                for e in errs:
                    print(f"FAIL: TOS DSP streams: {e}", file=sys.stderr)
                fails += 1
            else:
                print(f"PASS: TOS 4.04 Dsp_InStream ({NBI} blocks of {BI} words) and Dsp_OutStream "
                      f"({NBO} blocks of {BO}), each alone ({info})")

        if 4 in cases:
            # Cas 4 : appels restants (indicateurs, commande hôte, blocs typés).
            prg = d / "DSPMISC.PRG"
            write_prg(prg, program_misc())
            files = {"AUTO/DSPMISC.PRG": prg.read_bytes(),
                     "P8.LOD": lod("P8", dsp_misc(), {0x26: [0x200058, 0x000000]})}   # add y0,b ; nop
            data = run_case(rom, files, max(args.frames, 2200), RES, 0x160, d, args.falcon_cpu)
            errs, info = (["headless run failed"], "") if data is None else check_misc(data)
            if errs:
                for e in errs:
                    print(f"FAIL: TOS DSP misc calls: {e}", file=sys.stderr)
                fails += 1
            else:
                print("PASS: TOS 4.04 Dsp_GetWordSize, Dsp_GetProgAbility, Dsp_Hf0-3, Dsp_HStat, "
                      f"Dsp_TriggerHC, Dsp_BlkWords, Dsp_BlkBytes, Dsp_DoBlock, Dsp_MultBlocks ({info})")
        if 5 in cases:
            # Cas 5 : rafales sans poignée de main (bootstrap, puis mots à la cadence de Warum).
            prg = d / "DSPBURST.PRG"
            write_prg(prg, program_burst())
            data = run_case(rom, {"AUTO/DSPBURST.PRG": prg.read_bytes()}, max(args.frames, 2200),
                            RES5, 4 + 4 * NPASS5 * NB5, d, args.falcon_cpu)
            expected = DATA5 * NPASS5
            if data is None:
                print("FAIL: host burst: headless run failed", file=sys.stderr)
                fails += 1
            else:
                magic, *got = struct.unpack(f">4s{len(expected)}I", data)
                if magic != b"DSPB":
                    print("FAIL: host burst: no reply from the DSP (a word was overwritten in TX, "
                          f"marker {magic!r})", file=sys.stderr)
                    fails += 1
                elif got != expected:
                    i = next(i for i, word in enumerate(got) if word != expected[i])
                    print(f"FAIL: host burst word {i + 1}: DSP ${got[i]:06x}, expected ${expected[i]:06x}",
                          file=sys.stderr)
                    fails += 1
                else:
                    print(f"PASS: {rom.name}: 512 words to the bootstrap ROM and {NPASS5 * NB5} "
                          "unrolled move.w to a 26 Tc DSP loop, no handshake, every word returned in order")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
