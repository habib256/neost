#!/usr/bin/env python3
"""Falcon030 : un programme AUTO charge un programme dans le DSP56001 par le XBIOS de TOS 4.04.

Le programme 68030 (A:\\AUTO\\DSPTEST.PRG, disquette FAT12 générée) appelle Dsp_Lock,
Dsp_ExecBoot (reset du DSP par le PSG, chargement par la ROM de bootstrap du DSP56001),
puis Dsp_BlkUnpacked pour envoyer trois mots et en relire trois. Le programme DSP rend
2x + 1 pour chaque mot x. Le programme 68030 recopie le résultat de Dsp_Lock et les trois
mots relus à $200004 et pose « DSP! » à $200000 ; la mémoire est relue en fin de course.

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


def write_prg(path, words):
    text = b"".join(w.to_bytes(2, "big") for w in words)
    head = (0x601A).to_bytes(2, "big") + len(text).to_bytes(4, "big") + bytes(4 * 5) + bytes(2)
    path.write_bytes(head + text + bytes(4))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--frames", type=int, default=1500)
    args = parser.parse_args()
    rom = ROOT / "roms" / "tos404.img"
    if not rom.is_file():
        print(f"SKIP: optional Atari ROM missing ({rom.name})")
        return 77
    if not HEADLESS.is_file():
        print(f"Build required: {HEADLESS}", file=sys.stderr)
        return 2
    with tempfile.TemporaryDirectory(prefix="neost-falcon-dsp-") as work:
        d = Path(work)
        prg = d / "DSPTEST.PRG"
        disk = d / "dsp.st"
        write_prg(prg, assemble())
        write_floppy(disk, {"AUTO/DSPTEST.PRG": prg.read_bytes()})
        dump = d / "marker.bin"
        run = subprocess.run([str(HEADLESS), str(rom), "--machine", "falcon", "--mem", "4m",
                              "--disk", str(disk), "--disk-ro", "--frames", str(args.frames),
                              "--dump-at", str(args.frames - 1), f"{MARKER:x}", "20", str(dump)],
                             capture_output=True, text=True, timeout=300)
        if run.returncode or "CPU halted" in run.stderr:
            print(run.stderr, file=sys.stderr)
            return 1
        data = dump.read_bytes()
        magic, lock, *out = struct.unpack(">4sI3I", data)
        got = [v & 0xFFFFFF for v in out]
        if magic != b"DSP!":
            print(f"FAIL: AUTO program did not finish (marker {magic!r})", file=sys.stderr)
            return 1
        if lock & 0xFFFF:
            print(f"FAIL: Dsp_Lock returned ${lock:08x}", file=sys.stderr)
            return 1
        if got != EXPECTED:
            print("FAIL: DSP results " + " ".join(f"${v:06x}" for v in got)
                  + " expected " + " ".join(f"${v:06x}" for v in EXPECTED), file=sys.stderr)
            return 1
    print("PASS: TOS 4.04 loaded a DSP program with Dsp_ExecBoot and exchanged "
          f"{len(INPUTS)} words with Dsp_BlkUnpacked (2x + 1)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
