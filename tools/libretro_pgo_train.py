#!/usr/bin/env python3
"""libretro_pgo_train.py — charges d'entraînement du module libretro (PGO).

Le pendant de packaging/raspberry/pgo_train.sh pour le module : mêmes démos versionnées, jouées par
retro_run avec image et son. tools/build_libretro_pgo.sh le lance entre ses deux compilations ; avant le
2026-12-31, il n'entraînait que ST et STE, et le 68030, le VIDEL et le DSP sortaient comme du code froid.

    tools/libretro_pgo_train.py --module MODULE [--jobs 3] [--only MOTIF] [--time]

Une charge par processus (un profil chacune). Toutes doivent réussir : code 1 sinon.
--time : durée médiane d'un retro_run sur la fin de chaque charge, pour comparer deux modules.
(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
import argparse
import shutil
import statistics
import subprocess
import sys
import tempfile
import time
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
ETA = ROOT / "disks" / "etalons"
FALCON = {"neost_machine": "falcon", "neost_monitor": "color"}
# nom : contenu, programme de l'archive, options, trames, (trame d'appui, touche)
LOADS = {
    "overscan": (ETA / "nocooper.msa", None, {"neost_machine": "st"}, 1200, (900, "SPACE")),
    "cuddly": (ETA / "cuddly_demos.msa", None, {"neost_machine": "st"}, 1200, None),
    "spec512": (ETA / "spec512_view.st", None, {"neost_machine": "st"}, 402, None),
    "blitter": (ETA / "blitter_hog.st", None, {"neost_machine": "ste"}, 400, None),
    "dmasound": (ETA / "dmasnd_poll.st", None, {"neost_machine": "ste"}, 400, None),
    "mono": (ROOT / "disks" / "diskA.st", None, {"neost_machine": "ste", "neost_monitor": "mono"}, 300, None),
    "megaste": (ROOT / "disks" / "diskA.st", None, {"neost_machine": "megaste"}, 400, None),
    "tt": (None, None, {"neost_machine": "tt"}, 500, None),
    "falcon": (None, None, FALCON, 500, None),
    "sono": (ETA / "falcon" / "sono1_2.zip", "SL1_2.PRG", FALCON, 3500, (2000, "SPACE")),
    "lockup": (ETA / "falcon" / "Lockup_v13.zip", "DEMO.TOS", {**FALCON, "neost_ram": "14m"}, 3000, None),
    "electric": (ETA / "falcon" / "ELECTRIC.ZIP", "ELECTRIC.PRG", FALCON, 2500, None),
}


def play(name, module, timed):
    from libretro_frontend import Core
    content, program, options, frames, key = LOADS[name]
    with tempfile.TemporaryDirectory(prefix="neost-pgo-") as tmp:
        tmp = Path(tmp)
        system, saves, media = tmp / "system", tmp / "saves", tmp / "media"
        for d in (system / "neost", saves, media):
            d.mkdir(parents=True)
        for rom in ROOT.glob("roms/etos*uk.img"):
            shutil.copy(rom, system / "neost")
        if program:
            with zipfile.ZipFile(content) as z:          # archives versionnées du dépôt
                z.extractall(media)
            found = [p for p in media.rglob("*") if p.name.upper() == program]
            assert len(found) == 1, f"{program}: {found}"
            content = found[0]
        elif content:
            content = shutil.copy2(content, media)
        core = Core(Path(module).resolve(), system, str(saves), {"neost_clock": "fixed", **options}, 3, 0)
        assert core.load(content), core.messages
        times, pictures = [], set()
        for f in range(frames):
            if key and f in (key[0], key[0] + 10):
                core.key(key[1], f == key[0])
            t = time.perf_counter()
            core.run(1)
            if f >= frames - 300:
                times.append(time.perf_counter() - t)
                if program:
                    pictures.add(core.frame_hash())
        # Une démo Falcon arrêtée sur le bureau ou sur une erreur n'entraîne rien, sans rien dire.
        assert not program or len(pictures) > 30, f"{name}: {len(pictures)} pictures in 300 frames, not playing"
        core.lib.retro_unload_game()
        core.lib.retro_deinit()                          # le profil s'écrit à la sortie du processus
        return f"{statistics.median(times) * 1000:.3f} ms" if timed else "ok"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--module", required=True)
    ap.add_argument("--jobs", type=int, default=1)
    ap.add_argument("--only", default="")
    ap.add_argument("--time", action="store_true")
    ap.add_argument("--one", help=argparse.SUPPRESS)
    a = ap.parse_args()
    if a.one:
        print(play(a.one, a.module, a.time))
        return 0
    waiting, running, failed = [n for n in LOADS if a.only in n], {}, 0
    while waiting or running:
        while waiting and len(running) < max(1, a.jobs):
            n = waiting.pop(0)
            cmd = [sys.executable, __file__, "--module", a.module, "--one", n] + (["--time"] if a.time else [])
            running[n] = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, errors="replace")
        for n, p in list(running.items()):
            try:
                out, err = p.communicate(timeout=0.2)
            except subprocess.TimeoutExpired:
                continue
            del running[n]
            ok = p.returncode == 0
            failed += not ok
            print(f"  [pgo] {n:10} {out.strip().splitlines()[-1] if ok else 'FAILED'}", flush=True)
            if not ok:
                print("        " + "\n        ".join(err.strip().splitlines()[-4:]), flush=True)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
