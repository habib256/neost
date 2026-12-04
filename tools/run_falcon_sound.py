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
"""
import struct
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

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
        left, right = s[0::2], s[1::2]
        first = next((i for i, x in enumerate(left) if x), None)
        if first is None:
            print("FAIL: the DMA ramp is silent", file=sys.stderr)
            return 1
        tail = list(zip(left[first:], right[first:]))
        opposite = sum(1 for a, b in tail if abs(a + b) <= 2) / len(tail)
        levels = len({a for a, _ in tail})
        if opposite < 0.95 or levels < 1000:
            print(f"FAIL: ramp not recognised (L = -R on {opposite:.3f}, {levels} levels)", file=sys.stderr)
            return 1
        # Cadence : la rampe de N échantillons tourne en boucle à 25,175 MHz / 512
        # ([B] Toolkit Hardware.21, compatibilité STE 50 kHz) ; dans le dump à 48 kHz, une
        # chute de la voie gauche (repli de la rampe) toutes les 48000·N/49169,92 trames.
        # Un repli peut s'étaler sur deux échantillons du dump (rééchantillonnage) : une chute
        # ne compte qu'à plus de 8 échantillons de la précédente.
        wraps = []
        for i in range(first + 1, len(left)):
            if left[i - 1] - left[i] > 16384 and (not wraps or i - wraps[-1] > 8):
                wraps.append(i)
        if len(wraps) < 10:
            print(f"FAIL: ramp does not loop ({len(wraps)} wraps)", file=sys.stderr)
            return 1
        period = (wraps[-1] - wraps[0]) / (len(wraps) - 1)
        want = 48000 * N / (25175000 / 512)
        if abs(period / want - 1) > 0.002:
            print(f"FAIL: ramp period {period:.2f} samples, expected {want:.2f} "
                  f"(DMA rate {48000 * N / period:.1f} Hz)", file=sys.stderr)
            return 1
    print(f"PASS: Falcon DMA sound ramp through the Crossbar DAC "
          f"(L = -R on {opposite:.1%}, {levels} levels, {len(tail)} samples, "
          f"rate {48000 * N / period:.1f} Hz for {25175000 / 512:.1f})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
