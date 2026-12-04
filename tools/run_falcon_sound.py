#!/usr/bin/env python3
"""Falcon030 : un programme AUTO joue une rampe 16 bits stéréo par le DMA son du Crossbar.

Le programme (A:\\AUTO\\RAMP.PRG, disquette FAT12 générée) passe en superviseur, écrit à
$300000 une rampe de 1000 échantillons (gauche +64 par échantillon, droite = -gauche),
programme le début et la fin de trame ($FF8903-07, $FF890F-13), le mode 16 bits stéréo
à 50 kHz ($FF8921 = $43) et lance la lecture en boucle ($FF8901 = 3), puis pose « SND! »
à $200000. La matrice garde son réglage du reset (DAC ← DMA lecture, horloge 25,175 MHz).
Le dump --sound-dump doit contenir la rampe : voies opposées et des milliers de niveaux.

Registres : [B] Atari Falcon030 Toolkit Developer Documentation v1.1 (1993-02-01),
Hardware.19-33 ; [C] EmuTOS bios/dmasound.c. Rendu : core/Crossbar.cpp (render).

Second cas, sous TOS 4.04 seulement : le DSP joue par son SSI à travers la matrice. Le
programme A:\\AUTO\\SSI.PRG appelle Dsp_Lock, locksnd, Dsp_LodToBinary et Dsp_ExecProg
(A:\\SSI.LOD), dsptristate(1, 1) et devconnect(DSPXMIT, DAC, 25,175 MHz, prescale 1, sans
handshake) ([B] Toolkit Sound.6-8, opcodes 128, 137, 139). Le programme DSP règle le SSI
(CRA : mots de 16 bits ; CRB : émission), puis, à chaque TDE, émet une rampe et son opposé.
Le dump doit montrer deux voies opposées, et la dent de scie tourner à 25,175 MHz / 256 / 2.
"""
import struct
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

from run_falcon_dsp import (BUFB, D56, M68, RES, lod, m68_epilogue, m68_exec_lod, m68_name,
                            m68_prologue)
from run_libretro import write_floppy, write_prg

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
N, K = 1000, 64
PROGRAM = [
    0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F,            # Super(0)
    0x41F9, 0x0030, 0x0000,                            # lea $300000,a0
    0x343C, N - 1, 0x7600,                             # move.w #N-1,d2 ; moveq #0,d3
    0x30C3, 0x3803, 0x4444, 0x30C4,                    # move.w d3,(a0)+ ; d4 = -d3 ; move.w d4,(a0)+
    0xD67C, K, 0x51CA, 0xFFF2,                         # add.w #K,d3 ; dbra d2,boucle
    0x2208, 0x203C, 0x0030, 0x0000,                    # move.l a0,d1 ; move.l #$300000,d0
    0x43F8, 0x8900,                                    # lea $FFFF8900.w,a1
    0x01C9, 0x0001, 0x03C9, 0x000D,                    # movep.l d0,1(a1) ; movep.l d1,$D(a1)
    0x11FC, 0x0043, 0x8921,                            # move.b #$43,$FFFF8921.w
    0x11FC, 0x0003, 0x8901,                            # move.b #3,$FFFF8901.w
    0x23FC, 0x534E, 0x4421, 0x0020, 0x0000,            # move.l #'SND!',$200000
    0x4267, 0x4E41,                                    # Pterm0
]


SSI_INC = 0x2000                     # pas de la rampe par trame (16 bits hauts : +$20)
SSI_RATE = 25175000 / 256 / 2        # devconnect prescale 1 → diviseur 2


def dsp_ssi(network=False):
    """Programme DSP : SSI en émission 16 bits, rampe a1 et son opposé à chaque trame.
    [B] DSP56000 UM 1990 § 11 : CRA ($FFEC) WL = 16 bits (bits 14-13 = 10) ; CRB ($FFED) TE
    (bit 12) ; SSISR ($FFEE) bit 6 = TDE ; TX = $FFEF ; PCC ($FFE1) : broches du SSI.
    `network` : mode réseau (CRB MOD, bit 11) à deux créneaux par trame (CRA DC = 1,
    bits 12-8), la forme des lecteurs du Falcon ; sinon mode normal."""
    d = D56()
    d.movep_imm(0x2C, 0x004100 if network else 0x004000)   # CRA
    d.movep_imm(0x2D, 0x001800 if network else 0x001000)   # CRB : TE (+ MOD)
    d.movep_imm(0x21, 0x0001F8)                       # PCC : SSI (et SCI)
    d.movei(d.X0, SSI_INC)
    d.alu(d.CLR_A)
    d.label("loop")
    d.wait_pp(0x2E, 6); d.movep_to(d.A1, 0x2F)        # gauche = rampe
    d.alu(d.TFR_A_B); d.alu(d.NEG_B)
    d.wait_pp(0x2E, 6); d.movep_to(d.B1, 0x2F)        # droite = -rampe
    d.alu(d.ADD_X0_A); d.jmp("loop")
    return d.code()


def program_ssi(text_bytes=0):
    m = M68()
    m68_prologue(m, text_bytes)
    m.xbios(104, 0)                                   # Dsp_Lock
    m.xbios(128, 0)                                   # locksnd
    m68_exec_lod(m, "name", 16)
    m.emit(0x3F3C, 1, 0x3F3C, 1)                      # dsptristate(1, 1)
    m.xbios(137, 4)
    m.emit(0x3F3C, 1, 0x3F3C, 1, 0x3F3C, 0, 0x3F3C, 8, 0x3F3C, 1)   # protocole, prescale, horloge, DAC, DSPXMIT
    m.xbios(139, 10)                                  # devconnect
    m.emit(0x2740, 4)                                 # move.l d0,4(a3)
    m.emit(0x26BC, 0x5353, 0x4921)                    # move.l #'SSI!',(a3)
    m.label("halt"); m.rel(0x6000, "halt")
    m68_name(m, "name", "A:\\SSI.LOD")
    words = m68_epilogue(m)
    return words if text_bytes == 2 * len(words) else program_ssi(2 * len(words))


def judge_ramp(left, right, period, label):
    """Rampe en dent de scie sur une voie, l'opposé sur l'autre ; `period` en échantillons du
    dump. Rend un message d'échec ou None, et le résumé."""
    first = next((i for i, (a, b) in enumerate(zip(left, right)) if a or b), None)
    if first is None:
        return f"{label} is silent", ""
    tail = list(zip(left[first:], right[first:]))
    opposite = sum(1 for a, b in tail if abs(a + b) <= 2) / len(tail)
    rising = left if sum(1 for i in range(first + 1, len(left)) if left[i] > left[i - 1]) \
        > (len(left) - first) // 2 else right
    levels = len({a for a, _ in tail})
    if opposite < 0.95 or levels < 1000:
        return f"{label} not recognised (L = -R on {opposite:.3f}, {levels} levels)", ""
    # Un repli peut s'étaler sur deux échantillons du dump (rééchantillonnage) : une chute ne
    # compte qu'à plus de 8 échantillons de la précédente.
    wraps = []
    for i in range(first + 1, len(rising)):
        if rising[i - 1] - rising[i] > 16384 and (not wraps or i - wraps[-1] > 8):
            wraps.append(i)
    if len(wraps) < 10:
        return f"{label} does not loop ({len(wraps)} wraps)", ""
    got = (wraps[-1] - wraps[0]) / (len(wraps) - 1)
    if abs(got / period - 1) > 0.002:
        return f"{label} period {got:.2f} samples, expected {period:.2f}", ""
    return None, (f"L = -R on {opposite:.1%}, {levels} levels, {len(tail)} samples, "
                  f"period {got:.2f} for {period:.2f}")


def main() -> int:
    rom = ROOT / "roms" / "tos404.img"
    if not rom.is_file():
        print(f"SKIP: optional Atari ROM missing ({rom.name})")
        return 77
    if not HEADLESS.is_file():
        print(f"Build required: {HEADLESS}", file=sys.stderr)
        return 2
    with tempfile.TemporaryDirectory(prefix="neost-falcon-snd-") as work:
        d = Path(work)
        prg, disk, wav, mark = d / "RAMP.PRG", d / "ramp.st", d / "ramp.wav", d / "mark.bin"
        write_prg(prg, PROGRAM)
        write_floppy(disk, {"AUTO/RAMP.PRG": prg.read_bytes()})
        run = subprocess.run([str(HEADLESS), str(rom), "--machine", "falcon", "--mem", "4m",
                              "--disk", str(disk), "--disk-ro", "--frames", "1600",
                              "--sound-dump", str(wav), "--dump-at", "1599", "200000", "4", str(mark)],
                             capture_output=True, text=True, timeout=300)
        if run.returncode or "CPU halted" in run.stderr:
            print(run.stderr, file=sys.stderr)
            return 1
        if mark.read_bytes() != b"SND!":
            print("FAIL: AUTO program did not run", file=sys.stderr)
            return 1
        with wave.open(str(wav)) as w:
            raw = w.readframes(w.getnframes())
        s = struct.unpack(f"<{len(raw) // 2}h", raw)
        # Cadence : la rampe de N échantillons tourne en boucle à 25,175 MHz / 512
        # ([B] Toolkit Hardware.21, compatibilité STE 50 kHz) ; dans le dump à 48 kHz, une
        # chute de la voie gauche (repli de la rampe) toutes les 48000·N/49169,92 trames.
        err, info = judge_ramp(s[0::2], s[1::2], 48000 * N / (25175000 / 512), "DMA ramp")
        if err:
            print(f"FAIL: {err}", file=sys.stderr)
            return 1
        print(f"PASS: Falcon DMA sound ramp through the Crossbar DAC ({info})")

        # DSP → SSI → matrice → DAC, réglés par le XBIOS de TOS 4.04.
        prg, disk = d / "SSI.PRG", d / "ssi.st"
        write_prg(prg, program_ssi())
        write_floppy(disk, {"AUTO/SSI.PRG": prg.read_bytes(), "SSI.LOD": lod("SSI", dsp_ssi())})
        run = subprocess.run([str(HEADLESS), str(rom), "--machine", "falcon", "--mem", "4m",
                              "--disk", str(disk), "--disk-ro", "--frames", "2400",
                              "--sound-dump", str(wav), "--dump-at", "2399", f"{RES:x}", "8", str(mark)],
                             capture_output=True, text=True, timeout=600)
        if run.returncode or "CPU halted" in run.stderr:
            print(run.stderr, file=sys.stderr)
            return 1
        res = mark.read_bytes()
        # [C] Le D0 rendu par devconnect sous TOS 4.04 n'est pas le 0 documenté ($00002000
        # au banc) : seul le témoin est jugé.
        if res[:4] != b"SSI!":
            print(f"FAIL: SSI program did not finish (marker {res[:4]!r})", file=sys.stderr)
            return 1
        with wave.open(str(wav)) as w:
            raw = w.readframes(w.getnframes())
        s = struct.unpack(f"<{len(raw) // 2}h", raw)
        period = 48000 * (65536 / (SSI_INC >> 8)) / SSI_RATE
        err, info = judge_ramp(s[0::2], s[1::2], period, "DSP SSI ramp")
        if err:
            print(f"FAIL: {err}", file=sys.stderr)
            return 1
        print(f"PASS: TOS 4.04 devconnect: DSP SSI ramp through the matrix to the DAC ({info})")

        # Même chemin, SSI en mode réseau (deux créneaux par trame) : la forme comparée à
        # l'oracle Hatari a03cd7c3, qui n'émet rien en mode normal (cf. docs/FALCON_BRINGUP.md).
        write_floppy(disk, {"AUTO/SSI.PRG": prg.read_bytes(),
                            "SSI.LOD": lod("SSI", dsp_ssi(network=True))})
        run = subprocess.run([str(HEADLESS), str(rom), "--machine", "falcon", "--mem", "4m",
                              "--disk", str(disk), "--disk-ro", "--frames", "2400",
                              "--sound-dump", str(wav), "--dump-at", "2399", f"{RES:x}", "8", str(mark)],
                             capture_output=True, text=True, timeout=600)
        if run.returncode or "CPU halted" in run.stderr:
            print(run.stderr, file=sys.stderr)
            return 1
        if mark.read_bytes()[:4] != b"SSI!":
            print("FAIL: SSI program (network mode) did not finish", file=sys.stderr)
            return 1
        with wave.open(str(wav)) as w:
            raw = w.readframes(w.getnframes())
        s = struct.unpack(f"<{len(raw) // 2}h", raw)
        err, info = judge_ramp(s[0::2], s[1::2], period, "DSP SSI ramp (network mode)")
        if err:
            print(f"FAIL: {err}", file=sys.stderr)
            return 1
        print(f"PASS: DSP SSI in network mode, two slots per frame, to the DAC ({info})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
