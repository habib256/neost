#!/usr/bin/env python3
"""CoreMark sur ST, Mega STE, TT et Falcon contre les scores de machines de série.

CoreMark mesure la vitesse du processeur émulé contre l'horloge système émulée (_hz_200) :
il juge la durée des instructions, les états d'attente et la contention vidéo, d'un bloc.

[A] Scores de machines de série, wiki de Christian Zietz
    https://github.com/czietz/coremark/wiki/Results @ d9272da (messages sources sur
    forum.atari-home.de, topic 15024) : « Stock ST / MegaST / MegaSTE @ 8 MHz » 1.92 ;
    « MegaSTE @ 16 MHz, no cache » 2.12 ; « MegaSTE @ 16 MHz, cache on » 3.62 ;
    « Falcon @ 8 MHz, 16 colors » 3.17 ; « Falcon @ 16 MHz in Truecolor » 5.38 ;
    « Falcon @ 16 MHz in ST high » 6.49 ; « TT, ran from ST-RAM » 8.70. Deux décimales :
    ±0,5 % d'arrondi, plus la configuration non dite (TOS, moniteur, résolution exacte).
    Messages lus le 2026-12-28 : n° 50 (Arthur, 2019-03-02, « Standard Falcon030 ») 6.49 en ST haute, 5.12 en 256
    couleurs ; n° 79 (czietz, 2020-12-13) 6.35 en 16 couleurs à 16 MHz, 3.17 à 8 MHz, 5.38 en True Color.
[F] Moniteurs et définitions, que les messages ne disent pas : VGA pour le Falcon du n° 50, RGB 640×200 pour celui du
    n° 79. Seul ce choix laisse le même écart, -4 à -5 %, aux quatre modes à plans ; en VGA 640×480, les 16 couleurs à
    8 MHz tomberaient à -13 %. TT sans TT-RAM. Tranché par : les auteurs, ou un CoreMark au mode consigné.

Programme : coremark-68k.zip de la release « atari_port » (disks/etalons/coremark/, Apache-2.0,
portage de Christian Zietz). Sous EmuTOS, un lanceur en AUTO règle la vitesse
($FFFF8E21 sur Mega STE : bit 1 16 MHz, bit 0 cache ; bit 0 de $FFFF8007 sur Falcon) puis
lance C:\\COREMARK.TOS par Pexec ; le score est lu dans la console (--console-log). Sous TOS 3.06 UK, le bureau ouvre
!RUNME.TOS, qui exécute la commande du fichier AUTOEXEC.BAT de la distribution.

  python3 tools/run_coremark.py              # tous les cas, verdict
  python3 tools/run_coremark.py --only st-8  # un cas
  python3 tools/run_coremark.py --only tt-stram-tos306  # lanceur officiel depuis GEM
  python3 tools/run_coremark.py --tt-placement-disks build/tt-placement
  python3 tools/run_coremark.py --tt-layout-probes build/tt-placement

Verdict par cas : écart au score publié dans la tolérance (TOL) → OK ; au-delà → ÉCART.
Les cas marqués « connu » sont des écarts déjà au TODO. Ils s'affichent sans faire échouer le banc tant que --strict n'est pas donné. Un CoreMark qui ne se valide pas (« Correct
operation validated » absent) est toujours un échec : le CPU émulé calcule faux.

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
from __future__ import annotations

import argparse
import hashlib
import re
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
ARCHIVE = ROOT / "disks" / "etalons" / "coremark" / "coremark-68k.zip"
TOL = 0.02          # ±2 % : arrondi à deux décimales et dispersion de machines de série

# Réglage en superviseur, mots 68000.
MSTE = lambda v: [0x11FC, v & 0xFF, 0x8E21]          # move.b #v,$ffff8e21.w
FALCON_8MHZ = [0x08B8, 0x0000, 0x8007]               # bclr #0,$ffff8007.w
FALCON_16MHZ = [0x08F8, 0x0000, 0x8007]              # bset #0,$ffff8007.w

# (id, ROM, machine, mémoire, options, réglage, score publié, ligne du wiki, connu)
CASES = [
    ("st-8", "roms/etos192us.img", "st", "1m", [], [], 1.92,
     "Stock ST / MegaST / MegaSTE @ 8 MHz", False),
    ("megaste-8", "roms/etos256us.img", "megaste", "1m", [], MSTE(0x00), 1.92,
     "Stock ST / MegaST / MegaSTE @ 8 MHz", False),
    ("megaste-16", "roms/etos256us.img", "megaste", "1m", [], MSTE(0x02), 2.12,
     "MegaSTE @ 16 MHz, no cache", False),
    ("megaste-16-cache", "roms/etos256us.img", "megaste", "1m", [], MSTE(0x03), 3.62,
     "MegaSTE @ 16 MHz, cache on", False),
    ("falcon-16-sthigh", "roms/etos512us.img", "falcon", "4m",
     ["--monitor", "vga", "--desk-mode", "0098"], FALCON_16MHZ, 6.49,
     "Falcon @ 16 MHz in ST high", True),
    ("falcon-16-truecolor", "roms/etos512us.img", "falcon", "4m",
     ["--monitor", "rgb", "--desk-mode", "002C"], FALCON_16MHZ, 5.38,
     "Falcon @ 16 MHz in Truecolor", True),
    ("falcon-16-16col", "roms/etos512us.img", "falcon", "4m",
     ["--monitor", "rgb", "--desk-mode", "002A"], FALCON_16MHZ, 6.35,
     "68030 @ 16 MHz, Videomodus 16 Farben", True),
    ("falcon-16-256col", "roms/etos512us.img", "falcon", "4m",
     ["--monitor", "vga", "--desk-mode", "001B"], FALCON_16MHZ, 5.12,
     "Standard Falcon030, 256c", True),
    ("falcon-8-16col", "roms/etos512us.img", "falcon", "4m",
     ["--monitor", "rgb", "--desk-mode", "002A"], FALCON_8MHZ, 3.17,
     "Falcon @ 8 MHz, 16 colors", True),
    ("tt-stram", "roms/etos512us.img", "tt", "4m", [], [], 8.70,
     "TT, ran from ST-RAM", True),
    ("tt-stram-tos306", "roms/tos306uk.img", "tt", "4m",
     ["--auto", "!RUNME.TOS", "--scancode-at", "800", "39"], [], 8.70,
     "TT, ran from ST-RAM", True),
]


def launcher(setup: list[int], executable: bytes = b"C:\\COREMARK.TOS", *, retained_bytes: int = 1024) -> bytes:
    """PRG : Mshrink, Super, réglage, Super, Pexec(0, "C:\\COREMARK.TOS", "", NULL), Pterm0."""
    w = [0x2A6F, 0x0004, 0x4FFA, 0]                       # movea.l 4(sp),a5 ; lea pile(pc),sp
    fix = [(len(w) - 1, "stk")]
    w += [0x2F3C, 0x0000, retained_bytes, 0x2F0D, 0x4267, 0x3F3C, 0x004A, 0x4E41, 0x4FEF, 0x000C]
    w += [0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F, 0x2E00]  # Super(0) ; move.l d0,d7
    w += setup
    w += [0x2F07, 0x3F3C, 0x0020, 0x4E41, 0x5C8F]          # Super(d7)
    w += [0x42A7, 0x487A, 0]                               # clr.l -(sp) ; pea cmd(pc)
    fix.append((len(w) - 1, "cmd"))
    w += [0x487A, 0]                                       # pea nom(pc)
    fix.append((len(w) - 1, "name"))
    w += [0x4267, 0x3F3C, 0x004B, 0x4E41, 0x4FEF, 0x0010, 0x4267, 0x4E41]
    at = {}
    name = executable + bytes(1)
    if len(name) & 1:
        name += b"\0"
    at["name"] = len(w)
    w += [int.from_bytes(name[i:i + 2], "big") for i in range(0, len(name), 2)]
    at["cmd"] = len(w)
    w += [0] * 129                                         # ligne de commande vide, puis pile
    at["stk"] = len(w)
    w += [0]
    for idx, label in fix:
        w[idx] = (2 * (at[label] - idx)) & 0xFFFF
    text = b"".join(x.to_bytes(2, "big") for x in w)
    return (0x601A).to_bytes(2, "big") + len(text).to_bytes(4, "big") + bytes(22) + text + bytes(4)


def tt_layout_probe(program: bytes, stack_shift: int, data_shift: int) -> bytes:
    """Copie de diagnostic du port Atari. Les offsets sont relatifs au segment TEXT."""
    if hashlib.sha256(program).hexdigest() != "297c0b2a63b5b7f93cfd1ec7c027536d5ba4bdccdb487924d250a42d5ee37599":
        raise ValueError("version de COREMARK.TOS inconnue pour la sonde de placement")
    prg = bytearray(program)
    text = memoryview(prg)[28:]
    # Les JMP absolus de portable_malloc/free restent relogés par TOS. Leurs
    # nouvelles cibles occupent deux zones inutilisées de l'en-tête MiNT.
    text[0x2482:0x2486] = (0xA0).to_bytes(4, "big")
    text[0x2488:0x248C] = (0xC0).to_bytes(4, "big")
    alloc = [0x202F, 4, 0x5880, 0x2F00,    # move.l 4(sp),d0 ; addq.l #4,d0 ; move.l d0,-(sp)
             0x6100, 0x24A0, 0x588F,       # bsr.w malloc ($254A) ; addq.l #4,sp
             0x4A80, 0x6706,               # tst.l d0 ; beq.s au rts
             0x0680, 0, data_shift, 0x4E75]  # addi.l #décalage,d0 ; rts
    release = [0x202F, 4, 0x670A,          # move.l 4(sp),d0 ; beq.s au bra.w (NULL)
               0x0480, 0, data_shift,      # subi.l #décalage,d0
               0x2F40, 4, 0x6000, 0x256C]  # move.l d0,4(sp) ; bra.w free ($263E)
    for offset, words in ((0xA0, alloc), (0xC0, release)):
        text[offset:offset + 2 * len(words)] = b"".join(w.to_bytes(2, "big") for w in words)
    # Le démarrage de la libc réserve 68 octets sous le nouveau SP avant main.
    text[0x36EE:0x36F0] = (68 + stack_shift).to_bytes(2, "big")
    return bytes(prg)


def write_tt_placement_disks(directory: Path, *, probes: bool = False) -> None:
    """Disquettes TOS 3.06 natives avec deux placements du lanceur."""
    from run_libretro import write_floppy

    directory.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(ARCHIVE) as archive:
        files = {name: archive.read(name) for name in ("COREMARK.TOS", "!RUNME.TOS", "AUTOEXEC.BAT")}
    files["NEWDESK.INF"] = b"#a000000\r\n#Z 00 A:\\START.TOS@ \r\n#E 18 03 00 06\r\n"
    original = files["COREMARK.TOS"]
    for size in (1024, 1026):
        files["START.TOS"] = launcher([], br"A:\!RUNME.TOS", retained_bytes=size)
        variants = {f"tt-coremark-{size}": original}
        if probes:
            variants = {f"tt-probe-{size}-stack{stack}-data{data}": tt_layout_probe(original, stack, data)
                        for stack in (0, 2) for data in (0, 2)}
        for name, program in variants.items():
            path = directory / f"{name}.st"
            write_floppy(path, {**files, "COREMARK.TOS": program})
            print(path)


def run_case(case, work: Path) -> tuple[float | None, str]:
    cid, rom, machine, mem, opts, setup, *_ = case
    drive = work / cid
    drive.mkdir()
    with zipfile.ZipFile(ARCHIVE) as z:
        (drive / "COREMARK.TOS").write_bytes(z.read("COREMARK.TOS"))
        if cid == "tt-stram-tos306":
            # Parcours publié : le bureau ouvre le lanceur, qui lit AUTOEXEC.BAT.
            for name in ("!RUNME.TOS", "AUTOEXEC.BAT"):
                (drive / name).write_bytes(z.read(name))
        else:
            (drive / "AUTO").mkdir()
            (drive / "AUTO" / "A_CM.PRG").write_bytes(launcher(setup))
    log = work / f"{cid}.txt"
    cmd = [str(HEADLESS), str(ROOT / rom), "--machine", machine, "--mem", mem, "--no-disk",
           *opts, "--gemdos", str(drive), "--console-log", str(log), "--frames", "3000"]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=1200)
    text = log.read_text(errors="replace") if log.exists() else ""
    m = re.search(r"Iterations/Sec\s*:\s*([0-9.]+)", text)
    if r.returncode or "Correct operation validated" not in text or not m:
        return None, f"pas de résultat validé (code {r.returncode}) : " + " / ".join(text.splitlines()[-3:])
    return float(m.group(1)), ""


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--only", help="ids séparés par des virgules")
    ap.add_argument("--strict", action="store_true", help="les écarts connus échouent aussi")
    disks = ap.add_mutually_exclusive_group()
    disks.add_argument("--tt-placement-disks", metavar="DIR", type=Path,
                    help="écrire les deux disquettes de mesure pour un TT sous TOS 3.06")
    disks.add_argument("--tt-layout-probes", metavar="DIR", type=Path,
                       help="écrire les huit disquettes de diagnostic du placement du programme, de la pile et des données")
    a = ap.parse_args()
    if a.tt_layout_probes is not None:
        write_tt_placement_disks(a.tt_layout_probes, probes=True)
        return 0
    if a.tt_placement_disks is not None:
        write_tt_placement_disks(a.tt_placement_disks)
        return 0
    if not HEADLESS.exists():
        print(f"{HEADLESS} absent — cmake --build build", file=sys.stderr)
        return 2
    only = set(a.only.split(",")) if a.only else None
    cases = [c for c in CASES if not only or c[0] in only]
    failed = 0
    with tempfile.TemporaryDirectory(prefix="neost-coremark-") as tmp:
        for case in cases:
            cid, rom, *_, want, label, known = case
            if not (ROOT / rom).exists():
                print(f"  SKIP {cid}: {rom} absent")
                continue
            got, why = run_case(case, Path(tmp))
            if got is None:
                print(f"  FAIL {cid}: {why}")
                failed += 1
                continue
            dev = got / want - 1
            ok = abs(dev) <= TOL
            tag = "OK  " if ok else ("CONNU" if known and not a.strict else "ÉCART")
            print(f"  {tag} {cid:20s} {got:7.3f} it/s   fer {want:5.2f} ({dev:+6.1%})   [A] « {label} »")
            if not ok and (a.strict or not known):
                failed += 1
    print("CoreMark : " + ("OK" if not failed else f"{failed} cas hors tolérance (±{TOL:.0%})"))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
