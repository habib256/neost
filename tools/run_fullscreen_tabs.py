#!/usr/bin/env python3
# =============================================================================
#  run_fullscreen_tabs.py — les onglets à travers le plein écran, JOUÉS.
#
#  Défaut signalé le 2026-12-08 : l'écran du ST au premier plan, la carte de chaleur
#  rangée en onglet dans le même groupe ; après un aller-retour en plein écran
#  (Alt+Entrée), la carte revenait devant. Deux causes dans src/gui/DockLayout.cpp :
#  un onglet qui réapparaît prend le premier plan de son groupe (restoreFrontTabs), et
#  keepOffStScreen ressortait la fenêtre du groupe comme si elle venait d'être ouverte.
#
#  Lance le vrai GUI (./build/neost) et le pilote par --heat-at, comme
#  run_heatmap_gestures.py : il ouvre une vraie fenêtre et passe un instant en plein
#  écran (~15 s). HORS PALIER, à lancer à la main après un changement de l'ancrage ou
#  du plein écran. Config isolée (XDG_CONFIG_HOME temporaire).
#
#    python3 tools/run_fullscreen_tabs.py [--gui build/neost]
#
#  Code de sortie 0 si l'écran du ST reste devant, 1 sinon, 2 si le GUI est absent.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
import argparse
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STATE_RE = re.compile(r"\[heatmap\] state (\S+): .*docked=(\d) node=(\w+).* drawn=(\d)")
# Deux commandes d'ancrage : la première sort la carte de son nœud, la seconde la range
# en onglet avec l'écran du ST.
SCRIPT = ["dock Atari ST Screen", "wait 10", "dock Atari ST Screen", "wait 10", "state DOCKED",
          "tab Atari ST Screen", "wait 2", "click", "wait 8", "state BEFORE",
          "out", "wait 2", "key alt+enter", "wait 40", "key alt+enter", "wait 40", "state AFTER",
          "wait 20", "state LATER"]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[1] if __doc__ else None)
    ap.add_argument("--gui", default=str(ROOT / "build" / "neost"))
    ap.add_argument("--rom", default="roms/etos192us.img")
    a = ap.parse_args()
    if not Path(a.gui).exists():
        print(f"GUI absent : {a.gui}", file=sys.stderr)
        return 2
    args = [a.gui, a.rom, "--no-config", "--run-frames", "700", "--heat-at", "5", "open"]
    for command in SCRIPT:
        args += ["--heat-at", "300", command]
    with tempfile.TemporaryDirectory() as cfg:
        p = subprocess.run(args, cwd=ROOT, env=dict(os.environ, XDG_CONFIG_HOME=cfg),
                           capture_output=True, text=True, timeout=180)
    states = {m.group(1): m.groups()[1:] for m in map(STATE_RE.match, p.stderr.splitlines()) if m}
    if "script FAILED" in p.stderr or set(states) != {"DOCKED", "BEFORE", "AFTER", "LATER"}:
        print("ÉCHEC : le script de gestes n'est pas allé au bout", file=sys.stderr)
        return 1
    checks = [
        ("map docked as a tab beside the ST screen, in front", states["DOCKED"][0] == "1" and states["DOCKED"][2] == "1"),
        ("clicking the ST screen tab brings it in front", states["BEFORE"][2] == "0"),
        ("back from full screen: the ST screen is still in front", states["AFTER"][2] == "0"),
        ("and stays in front", states["LATER"][2] == "0"),
        ("the map is still docked in the same group", states["AFTER"][:2] == states["BEFORE"][:2]),
    ]
    for label, ok in checks:
        print(("OK    " if ok else "ÉCHEC ") + label)
    return 0 if all(ok for _, ok in checks) else 1


if __name__ == "__main__":
    sys.exit(main())
