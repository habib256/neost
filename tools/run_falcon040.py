#!/usr/bin/env python3
"""Falcon030 à 68040 générique (expérimental) : démarrage d'EmuTOS 512 Ko, cookies, sondes.

Ce banc N'EST PAS la mesure d'une carte réelle (Afterburner040, CT60) : il vérifie le
contrat d'un 68040 nu sur la carte mère du Falcon, comme `--cpulevel 4` d'Hatari
(docs/FALCON_BRINGUP.md § Falcon à 68040). Un programme AUTO lancé par EmuTOS
(roms/etos512us.img, libre) relève, dans la ST-RAM, puis `--dump-at` les lit :

  * les cookies `_CPU` et `_FPU` posés par EmuTOS ([C] EmuTOS bios/machine.c:673,689
    @ 05285e51 : 40 et $00080000 sur un 68040 avec FPU) ;
  * une erreur de bus sur E/S absente ($00F10000) et dans le trou de 32 bits
    ($40000000) : trame d'access error format $7, SSW, adresse de faute
    ([B] M68040UM/AD Rév. 1 (1993) § 8.4.6, p. 8-24 à 8-27) ;
  * la RAM rapide en $01000000 et l'image $FFxxxxxx de la carte mère ;
  * FADD/FMUL/FDIV/FSQRT exécutés, FSIN pris au vecteur 11 en format $2
    ([B] M68040UM § 9.6 et Table 9-10 p. 9-21 ; sans FPSP, fidèle) ;
  * deux fautes de page en mode utilisateur (lecture, puis écriture) reprises par RTE
    après validation du descripteur, l'écriture différée complétée depuis WB3
    ([B] M68040UM § 8.4.6.7 p. 8-27/8-28).

Puis un état est sauvé au milieu, rechargé, et la fin rejouée doit donner les mêmes octets.
Codes : 0 vert, 1 rouge, 77 ROM absente.
"""
import argparse
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from run_libretro import write_floppy, write_prg, SUPER
from timing_extended import Assembler

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
ROM = ROOT / "roms" / "etos512us.img"

RES = 0x300000          # relevés, dans la ST-RAM de 4 Mio
TBL = 0x310000          # tables de la MMU 040 : racine, pointeurs ($+200), pages ($+400)
PTR, PG = TBL + 0x200, TBL + 0x400
SLOTS = ["magic", "cpu", "fpu",
         "be_io_fmt", "be_io_ssw", "be_io_fa",
         "be_hole_fmt", "be_hole_ssw", "be_hole_fa",
         "fast_fault", "fast_ssw", "fast_fa", "fast_value",
         "mirror",
         "fp_fault", "fp_x1", "fp_x2", "fp_result",
         "fsin_fmt", "fsin_pc_minus_instr", "fsin_x",
         "pf_count", "pf_d2", "pf_mem",
         "pf1_fmt", "pf1_ssw", "pf1_fa", "pf1_pc", "pf1_wb3s",
         "pf2_fmt", "pf2_ssw", "pf2_fa", "pf2_pc", "pf2_wb3s",
         "ins1", "ins2", "fsin_instr", "alias", "ramtop", "ramvalid", "mxalloc"]
OFF = {name: 4 * i for i, name in enumerate(SLOTS)}


def slot(name):
    return RES + OFF[name]


def program():
    """Programme AUTO, indépendant de sa position : étiquettes en relatif au PC."""
    a = Assembler(0)
    del a.code[:4]                       # pas de magie de cartouche
    lea_abs = lambda reg, addr: (a.w(0x41F9 | reg << 9), a.long(addr))
    move_l_imm_abs = lambda value, addr: (a.w(0x23FC), a.long(value), a.long(addr))
    # Mxalloc(64 Kio, 1) : TT-RAM seule ([C] GEMDOS d'EmuTOS, xmaddalt en $01000000).
    a.w(0x3F3C, 0x0001, 0x2F3C); a.long(0x10000); a.w(0x3F3C, 0x0044, 0x4E41, 0x508F)
    a.w(0x2E00)                          # MOVE.L D0,D7 (gardé jusqu'après l'effacement)
    a.w(*SUPER)
    a.w(0x46FC, 0x2700)                  # MOVE #$2700,SR
    # Remise à zéro des relevés.
    lea_abs(0, RES); a.w(0x303C, len(SLOTS) - 1)
    a.label("clr_res"); a.w(0x4298); a.branch(0x51C8, "clr_res")   # CLR.L (A0)+ ; DBRA
    a.w(0x23C7); a.long(slot("mxalloc"))
    a.w(0x23F8, 0x05A4); a.long(slot("ramtop"))                        # ramtop
    a.w(0x23F8, 0x05A8); a.long(slot("ramvalid"))                      # ramvalid
    # Cookies : parcours de la jarre ($5A0).
    a.w(0x2078, 0x05A0)                  # MOVEA.L $5A0.w,A0
    a.label("jar"); a.w(0x2018); a.branch(0x6700, "jar_end")       # MOVE.L (A0)+,D0 ; BEQ
    a.w(0x2218)                          # MOVE.L (A0)+,D1
    a.w(0xB0BC); a.long(0x5F435055); a.w(0x6606, 0x23C1); a.long(slot("cpu"))
    a.w(0xB0BC); a.long(0x5F465055); a.w(0x6606, 0x23C1); a.long(slot("fpu"))
    a.branch(0x6000, "jar")
    a.label("jar_end")
    # Vecteurs : bus error (2), F-line (11), TRAP #0 (32), relatifs au VBR.
    a.w(0x4E7A, 0x9801)                  # MOVEC VBR,A1
    a.branch(0x41FA, "berr"); a.w(0x2348, 0x0008)
    a.branch(0x41FA, "fline"); a.w(0x2348, 0x002C)
    a.branch(0x41FA, "trap0"); a.w(0x2348, 0x0080)
    a.w(0x7E00)                          # MOQVEQ #0,D7 : erreurs de bus sondées, abandonnées

    def probe(name, body):
        lea_abs(6, slot(name))           # LEA slot,A6
        a.branch(0x4BFA, f"r_{name}")    # LEA reprise(PC),A5
        a.w(0x284F)                      # MOVEA.L SP,A4
        body()
        a.label(f"r_{name}")

    probe("be_io_fmt", lambda: (a.w(0x1039), a.long(0x00F10000)))      # MOVE.B $F10000,D0
    probe("be_hole_fmt", lambda: (a.w(0x1039), a.long(0x40000000)))    # MOVE.B $40000000,D0
    probe("fast_fault", lambda: (move_l_imm_abs(0x12345678, 0x01000000),
                                 a.w(0x2039), a.long(0x01000000),     # MOVE.L $01000000,D0
                                 a.w(0x23C0), a.long(slot("fast_value"))))
    move_l_imm_abs(0xA5A55A5A, 0x00380000)
    a.w(0x2039); a.long(0xFF380000); a.w(0x23C0); a.long(slot("mirror"))
    # FPU : sqrt((2 + 3) * 4 / 5) = 2.
    probe("fp_fault", lambda: (a.w(0xF23C, 0x4000), a.long(2), a.w(0xF23C, 0x4022), a.long(3),
                               a.w(0xF23C, 0x4023), a.long(4), a.w(0xF23C, 0x4020), a.long(5),
                               a.w(0xF200, 0x0004, 0xF200, 0x6000),
                               a.w(0x23C0), a.long(slot("fp_result"))))
    def fsin():
        a.branch(0x41FA, "fsin_at"); a.w(0x23C8); a.long(slot("fsin_instr"))
        a.label("fsin_at"); a.w(0xF200, 0x000E)                       # FSIN.X FP0
    lea_abs(6, slot("fsin_fmt")); a.branch(0x4BFA, "r_fsin"); a.w(0x284F); fsin(); a.label("r_fsin")
    # MMU 040 : racine, pointeurs, pages ; tout invalide sauf la descente vers PG.
    lea_abs(0, TBL); a.w(0x303C, 0x013F)
    a.label("clr_tbl"); a.w(0x4298); a.branch(0x51C8, "clr_tbl")
    move_l_imm_abs(PTR | 2, TBL); move_l_imm_abs(PG | 2, PTR)
    a.w(0x203C); a.long(TBL); a.w(0x4E7B, 0x0806, 0x4E7B, 0x0807)    # URP, SRP
    a.w(0x203C); a.long(0x00FFC000); a.w(0x4E7B, 0x0004)              # ITT0 : tout, deux modes
    a.w(0x203C); a.long(0x00FFA000); a.w(0x4E7B, 0x0006)              # DTT0 : tout, superviseur
    a.w(0x7000, 0x4E7B, 0x0005, 0x4E7B, 0x0007)                       # ITT1 = DTT1 = 0
    move_l_imm_abs(0x00020001, PG + 4 * 0x22)                         # $22000 → physique $20000
    move_l_imm_abs(0xCAFEBABE, 0x00020000)
    a.w(0x42B9); a.long(0x00021000)                                    # CLR.L $21000
    a.w(0xF518)                                                        # PFLUSHA
    a.w(0x203C); a.long(0x8000); a.w(0x4E7B, 0x0003)                   # TC : E, pages de 4 Kio
    a.w(0x7E01, 0x7C00)                                                # D7 = 1, D6 = 0
    lea_abs(6, slot("pf1_fmt"))
    a.branch(0x41FA, "ins1"); a.w(0x23C8); a.long(slot("ins1"))
    a.branch(0x41FA, "ins2"); a.w(0x23C8); a.long(slot("ins2"))
    a.branch(0x4BFA, "after_user"); a.w(0x284F)
    a.w(0x46FC, 0x0700)                                                # mode utilisateur, IPL 7
    a.label("ins1"); a.w(0x2439); a.long(0x00020000)                   # MOVE.L $20000,D2
    a.label("ins2"); a.w(0x23FC); a.long(0x11223344); a.long(0x00021000)
    # Attente en mode utilisateur, MMU active (~100 trames) : la fenêtre où le banc
    # sauve l'état, pour reprendre MMU 040, ATC et RAM rapide en plein programme.
    a.w(0x263C); a.long(0x00400000)                                    # MOVE.L #n,D3
    a.label("spin"); a.w(0x5383); a.branch(0x6600, "spin")             # SUBQ.L #1,D3 ; BNE
    a.w(0x2839); a.long(0x00022000)                                    # MOVE.L $22000,D4 (alias)
    a.w(0x4E40)                                                        # TRAP #0
    a.label("after_user")
    a.w(0x203C); a.long(0x46303430); a.w(0x23C0); a.long(slot("magic"))
    a.label("halt"); a.w(0x60FE)
    # TRAP #0 : relevés, MMU coupée, retour en superviseur hors de la trame.
    a.label("trap0")
    a.w(0x23C6); a.long(slot("pf_count")); a.w(0x23C2); a.long(slot("pf_d2"))
    a.w(0x23C4); a.long(slot("alias"))
    a.w(0x7000, 0x4E7B, 0x0003, 0xF518)                                # TC = 0, PFLUSHA
    a.w(0x23F9); a.long(0x00021000); a.long(slot("pf_mem"))
    a.w(0x7E00, 0x2E4C, 0x4ED5)                                        # D7=0 ; SP=A4 ; JMP (A5)
    # F-line : format/vecteur, PC empilé moins l'adresse de FSIN, mot d'EA ; abandon.
    a.label("fline")
    a.w(0x7000, 0x302F, 0x0006, 0x2CC0)
    a.w(0x202F, 0x0002, 0x90B9); a.long(slot("fsin_instr")); a.w(0x2CC0)
    a.w(0x2CEF, 0x0008, 0x2E4C, 0x4ED5)
    # Access error.
    a.label("berr")
    a.w(0x4A87); a.branch(0x6600, "pf")                                # TST.L D7 ; BNE pf
    a.w(0x7000, 0x302F, 0x0006, 0x2CC0)                                # format/vecteur
    a.w(0x7000, 0x302F, 0x000C, 0x2CC0)                                # SSW
    a.w(0x2CEF, 0x0014)                                                # FA
    a.w(0x2E4C, 0x4ED5)
    a.label("pf")
    a.w(0x48E7, 0xC080, 0x5286)                                        # MOVEM ; ADDQ #1,D6
    a.w(0x7000, 0x302F, 0x0012, 0x2CC0)                                # format/vecteur
    a.w(0x7000, 0x302F, 0x0018, 0x2CC0)                                # SSW
    a.w(0x2CEF, 0x0020, 0x2CEF, 0x000E)                                # FA, PC empilé
    a.w(0x7000, 0x302F, 0x001A, 0x2CC0)                                # WB3S
    a.w(0x202F, 0x0020, 0x2200, 0x0280); a.long(0xFFFFF000)
    a.w(0x0080); a.long(1)                                             # descripteur résident
    a.w(0xE089, 0xE889, 0x0281); a.long(0x3F); a.w(0xE589)
    lea_abs(0, PG); a.w(0x2180, 0x1800, 0xF518)                        # MOVE.L D0,(A0,D1.L)
    # [B] M68040UM § 8.4.6.7 : le gestionnaire complète les écritures différées (WB3).
    a.w(0x082F, 0x0007, 0x001B); a.branch(0x6700, "pf_done")
    a.w(0x206F, 0x0024, 0x20AF, 0x0028)
    a.label("pf_done")
    a.w(0x4CDF, 0x0103, 0x4E73)                                        # MOVEM ; RTE
    code, _ = a.finish()
    return code


def run(prg_words_dir, extra, frames, dump_frame, state=None):
    d = prg_words_dir
    dump = d / "dump.bin"
    dump.unlink(missing_ok=True)
    cmd = [str(HEADLESS), str(ROM), "--machine", "falcon", "--falcon-cpu", extra["cpu"],
           "--falcon-cpu-mhz", str(extra["mhz"]),
           "--mem", "4m", "--tt-ram", extra["ttram"], "--disk", str(d / "probe.st"), "--disk-ro",
           "--frames", str(frames), "--dump-at", str(dump_frame), f"{RES:x}", str(4 * len(SLOTS)),
           str(dump)]
    if state:
        cmd += state
    cmd += ["--probe", f"magic={RES:x}:4", "--probe", f"ins={slot('ins2'):x}:4",
            "--probe-every", "10"]
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=600)
    if r.returncode or "CPU halted" in r.stderr:
        raise ValueError(f"headless failed (rc={r.returncode}): {r.stderr[-800:]}")
    raw = dump.read_bytes()
    # Trames où la MMU est active en mode utilisateur : fautes prises, fin non atteinte.
    window = [int(l.split()[1][6:]) for l in r.stdout.splitlines()
              if l.startswith("probe ") and "magic=0x00000000" in l and "ins=0x00000000" not in l]
    return {n: struct.unpack_from(">I", raw, OFF[n])[0] for n in SLOTS}, window


def verdicts(v, cpu):
    fpu = cpu == "68040"
    exp = [
        ("magic", v["magic"] == 0x46303430, "program ran to its end"),
        ("_CPU", v["cpu"] == 40, f"_CPU = {v['cpu']}"),
        ("_FPU", v["fpu"] == (0x00080000 if fpu else 0), f"_FPU = ${v['fpu']:08X}"),
        ("bus error, absent I/O", v["be_io_fmt"] == 0x7008 and v["be_io_fa"] == 0x00F10000
         and v["be_io_ssw"] & 0x0100, f"format/vector ${v['be_io_fmt']:04X}, SSW ${v['be_io_ssw']:04X},"
         f" FA ${v['be_io_fa']:08X}"),
        ("bus error, 32-bit hole", v["be_hole_fmt"] == 0x7008 and v["be_hole_fa"] == 0x40000000,
         f"format/vector ${v['be_hole_fmt']:04X}, FA ${v['be_hole_fa']:08X}"),
        ("fast RAM seen by EmuTOS", v["ramtop"] == 0x02000000 and v["ramvalid"] == 0x1357BD13
         and 0x01000000 <= v["mxalloc"] < 0x02000000,
         f"ramtop ${v['ramtop']:08X}, ramvalid ${v['ramvalid']:08X}, Mxalloc(64 KiB, TT-RAM) = ${v['mxalloc']:08X}"),
        ("fast RAM", v["fast_fault"] == 0 and v["fast_value"] == 0x12345678,
         f"fault ${v['fast_fault']:04X}, read ${v['fast_value']:08X}"),
        ("$FFxxxxxx image", v["mirror"] == 0xA5A55A5A, f"read ${v['mirror']:08X}"),
        ("page faults", v["pf_count"] == 2 and v["pf_d2"] == 0xCAFEBABE and v["pf_mem"] == 0x11223344,
         f"{v['pf_count']} faults, D2 ${v['pf_d2']:08X}, memory ${v['pf_mem']:08X}"),
        ("MMU alias after the wait", v["alias"] == 0xCAFEBABE,
         f"user read of $22000 (mapped to $20000) = ${v['alias']:08X}"),
        # [B] M68040 User's Manual (1993) § 8.4.6 et p. 8-28 : une lecture fautive est
        # relancée (PC = l'instruction) ; une écriture fautive reste en attente dans le
        # cadre, l'instruction est terminée (PC = la suivante, ici 10 octets plus loin).
        # [D] Hatari src/cpu/gencpu.c:2531-2540 @ 36a8acf0. Linux en dépend : relancer
        # un « add.l d1,4(a0) » après la réécriture l'applique deux fois.
        ("page fault 1 (read)", v["pf1_fmt"] == 0x7008 and v["pf1_fa"] == 0x20000
         and v["pf1_ssw"] & 0x0400 and v["pf1_ssw"] & 0x0100 and v["pf1_pc"] == v["ins1"],
         f"format ${v['pf1_fmt']:04X}, SSW ${v['pf1_ssw']:04X}, FA ${v['pf1_fa']:08X},"
         f" PC-ins {v['pf1_pc'] - v['ins1']:+d}"),
        ("page fault 2 (write)", v["pf2_fmt"] == 0x7008 and v["pf2_fa"] == 0x21000
         and v["pf2_ssw"] & 0x0400 and not v["pf2_ssw"] & 0x0100 and v["pf2_pc"] == v["ins2"] + 10,
         f"format ${v['pf2_fmt']:04X}, SSW ${v['pf2_ssw']:04X}, FA ${v['pf2_fa']:08X},"
         f" WB3S ${v['pf2_wb3s']:02X}, PC-ins {v['pf2_pc'] - v['ins2']:+d}"),
    ]
    if fpu:
        exp += [("FPU arithmetic", v["fp_fault"] == 0 and v["fp_result"] == 2,
                 f"fault ${v['fp_fault']:04X}, sqrt((2+3)*4/5) = {v['fp_result']}"),
                ("FSIN unimplemented", v["fsin_fmt"] == 0x202C and v["fsin_pc_minus_instr"] == 4,
                 f"format/vector ${v['fsin_fmt']:04X}, PC-FSIN {v['fsin_pc_minus_instr']}")]
    else:
        # [B] M68040UM annexe A.5 : format $4 sur le 68LC040. Moira prend la F-line en
        # format $0 : écart connu (docs/FALCON_BRINGUP.md), relevé sans verdict.
        exp += [("FPU absent (F-line)", (v["fp_fault"] & 0x0FFF) == 0x02C,
                 f"format/vector ${v['fp_fault']:04X} (silicon: $402C)")]
    return exp


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cpu", choices=("68040", "68lc040"), default="68040")
    parser.add_argument("--mhz", type=int, choices=(16, 32), default=16)
    parser.add_argument("--frames", type=int, default=1600)
    args = parser.parse_args()
    if not ROM.is_file():
        print(f"SKIP: {ROM.name} missing")
        return 77
    if not HEADLESS.is_file():
        print(f"Build required: {HEADLESS}", file=sys.stderr)
        return 2
    with tempfile.TemporaryDirectory(prefix="neost-f040-") as work:
        d = Path(work)
        prg = d / "F040.PRG"
        code = program()
        write_prg(prg, [struct.unpack_from(">H", code, i)[0] for i in range(0, len(code), 2)])
        write_floppy(d / "probe.st", {"AUTO/F040.PRG": prg.read_bytes()})
        cfg = {"cpu": args.cpu, "mhz": args.mhz, "ttram": "16m"}
        try:
            v, window = run(d, cfg, args.frames, args.frames - 1)
        except ValueError as exc:
            print(f"FAIL: {exc}", file=sys.stderr)
            return 1
        bad = 0
        for name, ok, detail in verdicts(v, args.cpu):
            print(f"{'PASS' if ok else 'FAIL'}: {name}: {detail}")
            bad += not ok
        # Reprise d'état : sauvé pendant l'attente en mode utilisateur (MMU 040 active,
        # deux fautes reprises, RAM rapide écrite), rechargé, mêmes relevés.
        state = d / "mid.state"
        if len(window) < 3:
            print(f"FAIL: no frame with the MMU on in user mode to save at ({window})")
            return 1
        mid = window[len(window) // 2]
        try:
            run(d, cfg, mid, mid - 1, ["--save-state", str(state)])
            v2, _ = run(d, cfg, args.frames - mid, args.frames - mid - 1, ["--load-state", str(state)])
        except ValueError as exc:
            print(f"FAIL: state resume: {exc}", file=sys.stderr)
            return 1
        same = v2 == v
        print(f"{'PASS' if same else 'FAIL'}: state saved at frame {mid} (MMU on, user mode), reloaded: "
              f"{'same' if same else 'different'} probe results")
        bad += not same
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
