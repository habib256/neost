#!/usr/bin/env python3
"""Falcon030 : sauvegarde et reprise d'état, déterminisme à l'octet (lot K).

Deux juges par scénario, sur les recettes des bancs Falcon (images générées ici) :
  1. suite d'empreintes : une exécution continue imprime l'empreinte de l'état complet
     (--state-hash-every K) ; une seconde s'arrête à la trame M et écrit l'état
     (--save-state) ; une troisième le recharge (--load-state) et continue. Les
     empreintes de la reprise doivent être celles de l'exécution continue, trame pour
     trame (M + K, M + 2K, …) ;
  2. --save-state-test, la sauvegarde placée en pleine trame par --state-test-steps, ou au
     pas d'instruction près dans une activité par --state-test-when (commande IDE, DMA
     SCSI, DMA son, DSP en exécution) : la machine continue 200 trames, recharge l'état et
     rejoue ; état re-sérialisé et écran identiques. Le journal « Falcon at save » dit ce
     qui était en cours ; chaque scénario exige que son activité y figure au moins une fois.

Scénarios : TOS 4.04 sans disque (DSP chargé par TOS), programme DSP occupé en continu,
son DMA en lecture, disque IDE et disque SCSI sous EmuTOS 512k (lectures du GEMDOS),
modes VIDEL entrelacé et 16 bits sous EmuTOS 512k, couleur 0 changée à chaque trame (l'image
affichée en pleine trame, celle de la trame précédente, doit être celle de la reprise :
« screen at resume »). Médias : une copie par exécution,
jamais l'image d'origine. L'empreinte de l'état couvre l'identité des disques (chemin, taille,
date) : chaque exécution reçoit sa copie au MÊME chemin, à la même date.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import run_falcon_dsp as fdsp
import run_falcon_ide as fide
import run_falcon_scsi as fscsi
import run_falcon_sound as fsnd
import run_falcon_video as fvid
from run_libretro import write_floppy, write_prg

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
TOS = ROOT / "roms" / "tos404.img"
EMUTOS = ROOT / "roms" / "etos512us.img"

# Programme DSP occupé sans fin : move #1,x0 ; add x0,a ; jmp 2 ([B] DSP56000 UM, annexe A).
# Dsp_BlkUnpacked attend alors un DSP qui ne lit jamais : le 68030 scrute le port hôte.
DSP_BUSY = [0x44F400, 0x000001, 0x200040, 0x0C0002]

# Couleur Falcon 0 changée à chaque trame : Super(0), puis sans fin Vsync() et
# addi.l #$04000000,$FFFF9800.w (rouge + 4). Chaque trame diffère de la précédente : une
# reprise en pleine trame doit montrer l'image de la trame d'avant, pas celle en cours.
PALETTE_CYCLE = [0x42A7, 0x3F3C, 0x0020, 0x4E41, 0x5C8F,
                 0x3F3C, 0x0025, 0x4E4E, 0x548F, 0x06B8, 0x0400, 0x0000, 0x9800, 0x60EE]


def run(cmd, timeout=900):
    return subprocess.run([str(c) for c in cmd], capture_output=True, text=True, timeout=timeout)


def hashes(out):
    # « parked » : une instruction franchit la fin de trame (Machine::parkedInInstruction),
    # l'état ne se hache pas ; la reprise doit retrouver la même instruction garée.
    return {int(m.group(1)): m.group(2)
            for m in re.finditer(r"state-hash frame=(\d+) ([0-9a-f]+|parked)", out)}


class Scenario:
    def __init__(self, name, rom, args, total, every, saves, tests, needs, media=()):
        self.name, self.rom, self.args = name, rom, args
        self.total, self.every, self.saves, self.tests = total, every, saves, tests
        self.needs = needs          # mot du journal « Falcon at save » exigé, ou None
        self.media = media          # [(option, image d'origine)] copiées pour chaque exécution


MEDIA_TIME = 1_700_000_000   # date fixe des copies : l'identité des disques entre dans l'empreinte


def media_args(sc, d, fresh=True):
    out = []
    for opt, src in sc.media:
        dst = d / f"run-{src.name}"
        if fresh:
            shutil.copyfile(src, dst)
            os.utime(dst, (MEDIA_TIME, MEDIA_TIME))
        out += [opt, dst]
    return out


def judge(sc, d, quick):
    base = [HEADLESS, sc.rom, "--machine", "falcon", *sc.args]
    fails = 0
    # 1. Suite d'empreintes.
    cont = run([*base, *media_args(sc, d), "--frames", sc.total, "--state-hash-every", sc.every])
    want = hashes(cont.stdout)
    if cont.returncode or len(want) != sc.total // sc.every:
        print(f"FAIL: {sc.name}: continuous run rc={cont.returncode}, {len(want)} hashes\n"
              f"{cont.stderr[-1500:]}")
        return 1
    for m in (sc.saves[:1] if quick else sc.saves):
        state = d / f"{sc.name}-{m}.state"
        sv = run([*base, *media_args(sc, d), "--frames", m, "--save-state", state])
        # La reprise trouve le disque tel que la sauvegarde l'a laissé (même chemin, même date).
        ld = run([*base, *media_args(sc, d, fresh=False), "--load-state", state, "--frames", sc.total - m,
                  "--state-hash-every", sc.every])
        got = {f + m: h for f, h in hashes(ld.stdout).items()}
        size = state.stat().st_size if state.is_file() else 0
        state.unlink(missing_ok=True)
        bad = sorted(f for f, h in got.items() if want.get(f) != h)
        if sv.returncode or ld.returncode or not got or bad:
            fails += 1
            print(f"FAIL: {sc.name}: saved at frame {m} (rc {sv.returncode}/{ld.returncode}), "
                  f"{len(got)} hashes after reload, first mismatch at frame {bad[0] if bad else '-'}\n"
                  f"{(sv.stderr + ld.stderr)[-1500:]}")
        else:
            print(f"PASS: {sc.name}: saved at frame {m} ({size} bytes), {len(got)} hashes up to "
                  f"frame {sc.total} identical to the continuous run", flush=True)
    # 2. Reprise en pleine trame.
    seen = set()
    for frames, steps, when in (sc.tests[:1] if quick else sc.tests):
        extra = ["--state-test-steps", steps] if steps else []
        if when:
            extra += ["--state-test-when", when]
        r = run([*base, *media_args(sc, d), "--frames", frames, *extra, "--save-state-test"])
        at = next((l for l in r.stderr.splitlines() if "Falcon at save" in l), "")
        verdict = next((l for l in r.stderr.splitlines() if "re-serialized state" in l), "")
        activity = at.split("Falcon at save:", 1)[-1].strip()
        if r.returncode or "OK (identical)" not in verdict or "DIFF" in verdict:
            fails += 1
            print(f"FAIL: {sc.name}: --save-state-test at frame {frames} + {steps} steps {when or ''} "
                  f"(rc {r.returncode}) [{activity}]\n{r.stderr[-1500:]}")
            continue
        seen.add(activity)
        where = f"inside {when}" if when else f"+ {steps} steps"
        print(f"PASS: {sc.name}: in-frame save at frame {frames} {where} [{activity}]", flush=True)
    if sc.needs and not any(sc.needs in a for a in seen):
        fails += 1
        print(f"FAIL: {sc.name}: no save point fell inside the activity '{sc.needs}'")
    return fails


def scenarios(d):
    out = []
    if TOS.is_file():
        out.append(Scenario("tos404-boot", TOS, ["--mem", "4m", "--no-disk"], 600, 10,
                            [150, 30, 400], [(150, 30000, None), (20, 5000, None)], None))
        dsp = d / "dsp.st"
        fdsp.DSP_CODE = DSP_BUSY
        prg = d / "DSPBUSY.PRG"
        fdsp.write_prg(prg, fdsp.assemble())
        write_floppy(dsp, {"AUTO/DSPBUSY.PRG": prg.read_bytes()})
        out.append(Scenario("dsp-busy", TOS, ["--mem", "4m", "--disk", dsp, "--disk-ro"], 1600, 10,
                            [1500, 1550], [(1500, 20000, "dsp"), (1560, 7000, None)], "DSP running"))
        snd = d / "ramp.st"
        prg = d / "RAMP.PRG"
        write_prg(prg, fsnd.PROGRAM)
        write_floppy(snd, {"AUTO/RAMP.PRG": prg.read_bytes()})
        out.append(Scenario("sound-dma", TOS, ["--mem", "4m", "--disk", snd, "--disk-ro"], 1600, 10,
                            [1500, 1550], [(1500, 20000, "sound"), (1560, 7000, None)], "sound DMA running"))
    if EMUTOS.is_file():
        prg = d / "FIDE.PRG"
        write_prg(prg, [0x23FC, 0x4649, 0x4445, 0x0020, 0x0000, 0x4267, 0x4E41])
        files = {"AUTO/FIDE.PRG": prg.read_bytes()}
        ide = d / "ide.raw"
        ide.write_bytes(fide.ide_disk(files))
        scsi = d / "scsi.raw"
        scsi.write_bytes(fscsi.scsi_disk(files))
        emu = ["--mem", "4m", "--no-disk"]
        # Sauvegardes au pas près dans une commande IDE ou un DMA SCSI (lecture des secteurs
        # par EmuTOS au démarrage), puis plus loin, en pleine trame.
        out.append(Scenario("ide-emutos", EMUTOS, emu, 900, 10, [300, 600],
                            [(300, 0, "ide"), (600, 12000, None)], "IDE transferring", [("--ide", ide)]))
        out.append(Scenario("scsi-emutos", EMUTOS, emu, 900, 10, [100, 600],
                            [(100, 0, "scsi"), (600, 12000, None)], "SCSI DMA in progress", [("--scsi", scsi)]))
        for mode, monitor, w, h, bpp in ((0x012A, "rgb", 640, 400, 4), (0x0064, "rgb", 384, 240, 16)):
            disk = d / f"videl{mode:04x}.st"
            write_floppy(disk, {"AUTO/VIDEL.PRG": fvid.program(mode, w, h, bpp)})
            out.append(Scenario(f"videl-{monitor}-{mode:04x}", EMUTOS,
                                ["--mem", "4m", "--monitor", monitor, "--disk", disk, "--disk-ro"],
                                2400, 20, [2300], [(2300, 25000, None)], None))
        prg = d / "CYCLE.PRG"
        write_prg(prg, PALETTE_CYCLE)
        cycle = d / "cycle.st"
        write_floppy(cycle, {"AUTO/CYCLE.PRG": prg.read_bytes()})
        out.append(Scenario("videl-palette-cycle", EMUTOS, ["--mem", "4m", "--disk", cycle, "--disk-ro"],
                            1600, 20, [1500], [(1500, 20000, None), (1550, 3000, None)], None))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--quick", action="store_true", help="un point de reprise par scénario")
    ap.add_argument("--only", action="append", help="scénario (préfixe du nom)")
    args = ap.parse_args()
    if not HEADLESS.is_file():
        print(f"Build required: {HEADLESS}", file=sys.stderr)
        return 2
    with tempfile.TemporaryDirectory(prefix="neost-falcon-state-") as tmp:
        d = Path(tmp)
        scs = [s for s in scenarios(d) if not args.only or any(s.name.startswith(o) for o in args.only)]
        if not scs:
            print("SKIP: no Falcon ROM (roms/tos404.img, roms/etos512us.img)")
            return 77
        fails = sum(judge(s, d, args.quick) for s in scs)
    print(f"{'PASS' if not fails else 'FAIL'}: Falcon save states, {len(scs)} scenarios, {fails} failures")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
