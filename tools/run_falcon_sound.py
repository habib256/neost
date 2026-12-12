#!/usr/bin/env python3
"""Falcon030 : un programme AUTO joue une rampe 16 bits stéréo par le DMA son du Crossbar.

Le programme (A:\\AUTO\\RAMP.PRG, disquette FAT12 générée) passe en superviseur, écrit à
$300000 une rampe de 1000 échantillons (gauche démarre à 1 et monte de 64,
droite = -gauche). La rampe évite -32768, dont l'opposé ne tient pas sur 16 bits.
Le programme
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

Quatrième cas, sous TOS 4.04 : le PSG enregistré par l'ADC du codec et le DMA
d'enregistrement (A:\\AUTO\\ADC.PRG). Le programme règle la voie A du YM2149 en carré
(Giaccess, période 64 : 1 958 Hz), appelle locksnd, soundcmd(ADCINPUT, PSG à gauche et à
droite) et les gains, setmode(16 bits stéréo), devconnect(ADC, DMAREC, 25,175 MHz,
prescale 1, sans handshake), setbuffer et buffoper(enregistrement), attend la fin du tampon
puis pose « ADC! ». Le tampon relu doit porter le carré sur les deux voies, à la fréquence
du PSG. [B] Toolkit Sound.2-8 (opcodes 128-139), Hardware.32 ; XBIOS 28 (Giaccess).
Hatari a03cd7c3 ne passe que le micro de l'hôte dans l'ADC vers la matrice
(crossbar.c:1896-1931) : pas d'oracle pour ce chemin.

Cinquième et sixième cas : l'entrée « Audio In », mêlée au PSG avant le codec ([B] Service
Guide C303062-001 § 2.2.2.1 ; Machine::falconAudioIn), injectée par --falcon-audio-in (un
sinus de 1 kHz à mi-échelle, WAV mono à 48 kHz). Le même ADC.PRG, voie A du PSG muette :
le tampon enregistré porte le sinus sur les deux voies, et rien sans injection. Puis le
bureau de TOS 4.04 seul (additionneur ADC + matrice, ADC sur le PSG) : le sinus s'entend
dans le dump du casque.
"""
import struct
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

from run_falcon_dsp import (BUFB, D56, M68, RES, lod, m68_epilogue, m68_exec_lod, m68_name,
                            m68_prologue, m68_wait_until)
from run_libretro import write_floppy, write_prg

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
N, K = 1000, 64
PROGRAM = [
    0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F,            # Super(0)
    0x41F9, 0x0030, 0x0000,                            # lea $300000,a0
    0x343C, N - 1, 0x7601,                             # move.w #N-1,d2 ; moveq #1,d3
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
    d.movei(d.A1, 0x100)                               # mot SSI initial = 1, évite $8000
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


ADC_BUF, ADC_LEN = RES + 0x100, 0x4000        # 4 096 paires de 16 bits, derrière le témoin
PSG_TP = 64                                   # période de ton : 250 000 / (2 × 64) Hz
# [B] Service Guide C303062-001 § 2.1.6, tableau du SDMA (p. PDF 30) : CLK2 = 32 MHz / 16, d'où
# une grille de 250 000 Hz (YM2149::kFalconYm250Hz) ; le bus ÷ 32 donnait 250 663 (+4,6 cents).
PSG_GRID_HZ = 250000


def program_adc(text_bytes=0, volume=15):
    m = M68()
    m68_prologue(m, text_bytes)
    m.xbios(128, 0)                                   # locksnd
    # Voie A : ton seul ; port A et port B gardés en sortie (R7 bits 7-6 : IOA4 tient le
    # reset du DSP, IOA7 celui de l'IDE). Giaccess(donnée, registre | $80).
    for reg, val in ((0, PSG_TP), (1, 0), (7, 0xFE), (8, volume)):
        m.emit(0x3F3C, reg | 0x80, 0x3F3C, val)
        m.xbios(28, 4)
    m.emit(0x3F3C, 3, 0x3F3C, 5); m.xbios(130, 4)     # soundcmd(ADCINPUT, PSG G et D)
    m.emit(0x3F3C, 0x80, 0x3F3C, 2); m.xbios(130, 4)  # soundcmd(LTGAIN, 8)
    m.emit(0x3F3C, 0x80, 0x3F3C, 3); m.xbios(130, 4)  # soundcmd(RTGAIN, 8)
    m.emit(0x3F3C, 1); m.xbios(132, 2)                # setmode(16 bits stéréo)
    m.emit(0x3F3C, 0, 0x3F3C, 0); m.xbios(133, 4)     # settracks(0, 0)
    m.emit(0x3F3C, 1, 0x3F3C, 1, 0x3F3C, 0, 0x3F3C, 1, 0x3F3C, 3)   # protocole, prescale, horloge, DMAREC, ADC
    m.xbios(139, 10)                                  # devconnect
    m.push_l(ADC_BUF + ADC_LEN); m.push_l(ADC_BUF); m.emit(0x3F3C, 1)
    m.xbios(131, 10)                                  # setbuffer(enregistrement, début, fin)
    m.emit(0x3F3C, 4); m.xbios(136, 2)                # buffoper(RECORD_ENABLE)

    def done():
        m.emit(0x3F3C, 0xFFFF); m.xbios(136, 2)      # buffoper(-1) : état
        m.emit(0x0800, 2)                             # btst #2,d0
        m.rel(0x6700, "adc_done")                     # beq.w : enregistrement fini
    m68_wait_until(m, done, "adc_done")
    m.emit(0x26BC, 0x4144, 0x4321)                    # move.l #'ADC!',(a3)
    m.label("halt"); m.rel(0x6000, "halt")
    words = m68_epilogue(m)
    return words if text_bytes == 2 * len(words) else program_adc(2 * len(words), volume)


AIN_HZ, AIN_RATE = 1000.0, 48000


def write_audio_in(path, seconds=40):
    """Sinus de AIN_HZ à mi-échelle, WAV mono 16 bits à AIN_RATE Hz."""
    import math
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(AIN_RATE)
        w.writeframes(b"".join(struct.pack("<h", int(16384 * math.sin(2 * math.pi * AIN_HZ * i / AIN_RATE)))
                               for i in range(int(seconds * AIN_RATE))))


def sine_hz(x, rate):
    """Fréquence par passages à zéro (montants) et crête d'une voie."""
    up = sum(1 for a, b in zip(x, x[1:]) if a < 0 <= b)
    return up / (len(x) / rate), max(abs(v) for v in x)


def judge_adc(raw):
    """Carré du PSG sur les deux voies du tampon enregistré : rend (erreur, résumé)."""
    s = struct.unpack(f">{len(raw) // 2}h", raw)
    left, right = s[0::2], s[1::2]
    first = next((i for i, v in enumerate(left) if v), None)
    if first is None:
        return "recorded PSG buffer is silent", ""
    tail = list(range(first + 200, len(left)))
    if any(left[i] != right[i] for i in tail):
        return "left and right differ (the PSG is mono)", ""
    # Fréquence entre le premier et le dernier front montant : la résolution (un échantillon sur
    # ~4 000) sépare la grille de CLK2 de celle du bus (0,27 %), ce que le compte seul des
    # passages ne faisait pas.
    ups = [i for i in tail[1:] if left[i - 1] < 0 <= left[i]]
    peak = max(abs(left[i]) for i in tail)
    if len(ups) < 2:
        return "PSG square has no period in the buffer", ""
    hz = (len(ups) - 1) / ((ups[-1] - ups[0]) / (25175000 / 512))
    want = PSG_GRID_HZ / (2 * PSG_TP)
    if abs(hz / want - 1) > 0.001 or peak < 1000:
        return f"PSG square not recognised ({hz:.1f} Hz for {want:.1f}, peak {peak})", ""
    return None, f"{hz:.1f} Hz for {want:.1f}, peak {peak}, {len(tail)} pairs"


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
    # Le rééchantillonnage peut répartir un repli sur deux échantillons, et la sortie
    # casque réduit sa crête. Mesurer la chute sur deux pas et la rapporter à la
    # dynamique de la rampe mesurée. Ne compter qu'un repli dans huit échantillons.
    wraps = []
    threshold = (max(rising[first:]) - min(rising[first:])) / 4
    for i in range(first + 2, len(rising)):
        if rising[i - 2] - rising[i] > threshold and (not wraps or i - wraps[-1] > 8):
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

        # PSG → ADC → DMA d'enregistrement, réglés par le XBIOS de TOS 4.04.
        prg, disk, buf = d / "ADC.PRG", d / "adc.st", d / "adc.bin"
        write_prg(prg, program_adc())
        write_floppy(disk, {"AUTO/ADC.PRG": prg.read_bytes()})
        run = subprocess.run([str(HEADLESS), str(rom), "--machine", "falcon", "--mem", "4m",
                              "--disk", str(disk), "--disk-ro", "--frames", "1800",
                              "--dump-at", "1799", f"{RES:x}", str(0x100 + ADC_LEN), str(buf)],
                             capture_output=True, text=True, timeout=600)
        if run.returncode or "CPU halted" in run.stderr:
            print(run.stderr, file=sys.stderr)
            return 1
        dump = buf.read_bytes()
        if dump[:4] != b"ADC!":
            print(f"FAIL: ADC program did not finish (marker {dump[:4]!r})", file=sys.stderr)
            return 1
        err, info = judge_adc(dump[0x100:])
        if err:
            print(f"FAIL: {err}", file=sys.stderr)
            return 1
        print(f"PASS: TOS 4.04 devconnect: PSG through the codec ADC recorded by DMA ({info})")

        # Entrée « Audio In » : enregistrée par l'ADC (voie PSG), PSG muet ; sans injection, rien.
        ain = d / "ain.wav"
        write_audio_in(ain)
        write_prg(prg, program_adc(volume=0))
        write_floppy(disk, {"AUTO/ADC.PRG": prg.read_bytes()})
        got = {}
        for inject in (True, False):
            run = subprocess.run([str(HEADLESS), str(rom), "--machine", "falcon", "--mem", "4m",
                                  "--disk", str(disk), "--disk-ro", "--frames", "1800",
                                  *(["--falcon-audio-in", str(ain)] if inject else []),
                                  "--dump-at", "1799", f"{RES:x}", str(0x100 + ADC_LEN), str(buf)],
                                 capture_output=True, text=True, timeout=600)
            if run.returncode or "CPU halted" in run.stderr:
                print(run.stderr, file=sys.stderr)
                return 1
            dump = buf.read_bytes()
            if dump[:4] != b"ADC!":
                print(f"FAIL: ADC program did not finish (marker {dump[:4]!r})", file=sys.stderr)
                return 1
            v = struct.unpack(f">{ADC_LEN // 2}h", dump[0x100:0x100 + ADC_LEN])
            got[inject] = (v[0::2], v[1::2])
        left, right = got[True]
        tail = slice(400, None)
        hz, peak = sine_hz(left[tail], 25175000 / 512)
        mono = list(left[tail]) == list(right[tail])
        silent = max(abs(x) for x in got[False][0] + got[False][1]) == 0
        if abs(hz / AIN_HZ - 1) > 0.02 or peak < 1000 or not mono or not silent:
            print(f"FAIL: Audio In through the codec ADC: {hz:.1f} Hz for {AIN_HZ:.0f}, peak {peak}, "
                  f"{'mono' if mono else 'L != R'}, {'silent' if silent else 'NOT silent'} without injection",
                  file=sys.stderr)
            return 1
        print(f"PASS: Falcon Audio In mixed with the PSG into the codec ADC, recorded by DMA "
              f"({hz:.1f} Hz for {AIN_HZ:.0f}, peak {peak}, L = R, silent without injection)")

        # Entrée « Audio In » entendue au casque sous le bureau de TOS 4.04 (ADC sur le PSG,
        # additionneur ADC + matrice) ; sans injection, silence.
        levels = {}
        for inject in (True, False):
            out = d / f"ain-{int(inject)}.wav"
            run = subprocess.run([str(HEADLESS), str(rom), "--machine", "falcon", "--mem", "4m",
                                  "--no-disk", "--frames", "900", "--sound-dump", str(out),
                                  *(["--falcon-audio-in", str(ain)] if inject else [])],
                                 capture_output=True, text=True, timeout=600)
            if run.returncode:
                print(run.stderr, file=sys.stderr)
                return 1
            with wave.open(str(out)) as w:
                raw = w.readframes(w.getnframes())
            s2 = struct.unpack(f"<{len(raw) // 2}h", raw)
            last = s2[-2 * 48000 * 4:]                    # quatre dernières secondes
            levels[inject] = (sine_hz(last[0::2], 48000), max(abs(x) for x in last))
        (hz, peak), _ = levels[True]
        if abs(hz / AIN_HZ - 1) > 0.02 or peak < 1000 or levels[False][1] > 64:
            print(f"FAIL: Audio In at the headphone output: {hz:.1f} Hz, peak {peak}; "
                  f"without injection peak {levels[False][1]}", file=sys.stderr)
            return 1
        print(f"PASS: Falcon Audio In heard at the headphone output under TOS 4.04 "
              f"({hz:.1f} Hz, peak {peak}; {levels[False][1]} without injection)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
