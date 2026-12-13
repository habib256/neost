#!/usr/bin/env python3
"""Fenêtres d'information, palette de commandes et dispositions du GUI, pilotées à la souris et au clavier.

Le harnais --heat-at clique chaque élément à sa place, par son libellé ; un élément introuvable fait échouer le
script. Vérifie donc qu'une action trouvée a son effet : la ROM choisie est chargée, un niveau basculé propose
le retour, un accent change sans casser la trame.

  python3 tools/run_gui_windows.py [build/neost]

(c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test (domaine public).
"""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ROM = "roms/etos256fr.img"


def palette(text):
    """Ouvre la palette, tape, valide : Ctrl+Alt+K vient du rappel clavier du GUI."""
    return ["key ctrl+alt+k", "wait 4", f"type {text}", "wait 3", "key enter", "wait 6"]


def click(item):
    return [f"item {item}", "wait 2", "click left", "wait 6"]


CASES = {
    # nom : (ROM de départ, commandes, textes attendus sur stderr, textes interdits)
    "palette-rom-use": (palette("open roms") + ["item ROMs>##romfilter", "wait 2", "click left", "wait 3",
                                                "type 256 KB USA", "wait 4"] + click("ROMs>Use") + ["wait 10"],
                        ["etos256us.img", "live reconfigure"], []),
    "levels-fast-floppy": (palette("open emulation levels") + ["item levels>##levelfilter", "wait 2", "click left",
                                                               "wait 3", "type WD1772", "wait 4"]
                           + click("levels>Switch to H1") + ["item levels>Switch to L1", "wait 2"], [], []),
    "palette-keyboard-window": (palette("open atari keyboard") + ["inwin Keyboard", "wait 2"], [], []),
    "layouts": (palette("debug layout") + ["inwin Debugger", "wait 2"] + palette("music layout")
                + ["inwin Keyboard", "wait 2"] + palette("play layout") + ["inwin Disk", "wait 2"], [], []),
    "accent-and-thanks": (palette("accent amber") + palette("open thank") + ["item thanks>##roll", "wait 2",
                                                                            "click left", "wait 4"], [], []),
    "configuration-interface": (palette("interface accent") + click("Configuration>Red (Fuji)")
                                + click("Configuration>100 %"), [], []),
    "escape-closes-palette": (["key ctrl+alt+k", "wait 4", "type zzz", "wait 3", "key escape", "wait 4"]
                              + palette("open about") + ["item about>*Copy for a bug report", "wait 2"], [], []),
    "open-and-start": (["key ctrl+alt+o", "wait 10"], ["[open]", "opened.msa"], ["No file chooser"]),
    "states-and-screenshot": (palette("state in slot 2") + palette("from slot 2") + palette("from slot 7")
                              + ["key ctrl+alt+s", "wait 4"] + palette("open saved states")
                              + click("states>*Save in 2") + ["inwin Replace", "wait 2"]
                              + click("Replace a state>Save over it") + palette("open messages")
                              + ["item messages>Clear", "wait 2"],
                              ["save OK", "load OK", "This slot is empty", "[shot]"], []),
    "welcome-demo": (palette("open welcome") + click("welcome>*The Cuddly Demos") + ["wait 20"],
                     ["model 1040st: st, 1m, etos192fr.img"], []),
}
# Échecs que le parcours provoque exprès.
EXPECTED_FAILED = ("This slot is empty",)


def run(gui, name, commands, expected, forbidden):
    args = [gui, ROM, "--no-config", "--verbose", "--run-frames", "900"]
    for command in commands:                       # une commande due attend la fin de la précédente
        args += ["--heat-at", "60", command]
    with tempfile.TemporaryDirectory(prefix="neost-gui-windows-") as tmp:
        disk = Path(tmp) / "opened.msa"            # une copie : l'émulateur écrit dans l'image montée
        shutil.copy(ROOT / "disks" / "etalons" / "cuddly_demos.msa", disk)
        done = subprocess.run(args, cwd=ROOT, capture_output=True, text=True, timeout=180,
                              env=dict(os.environ, XDG_CONFIG_HOME=tmp, TMPDIR=tmp, NEOST_OPEN_FILE=str(disk)))
        shots = list(Path(tmp).glob("neost-harness/screenshots/*.png"))
        states = sorted(p.name for p in Path(tmp).glob("neost-harness/states/*"))
    log = done.stderr + done.stdout
    errors = [l for l in log.splitlines() if "FAILED" in l and not any(e in l for e in EXPECTED_FAILED)]
    if done.returncode:
        errors.append(f"code {done.returncode}")
    errors += [f"absent : {t}" for t in expected if t not in log]
    if name == "states-and-screenshot":
        if len(shots) != 1:
            errors.append(f"captures d'écran : {len(shots)} au lieu de 1")
        if states != ["slot2.state", "slot2.state.png", "slot2.state.txt"]:
            errors.append(f"fichiers d'états : {states}")
        if log.count("save OK") != 2:
            errors.append("remplacer l'emplacement 2 n'a rien écrit")
    errors += [f"présent : {t}" for t in forbidden if t in log]
    print(("ÉCHEC " if errors else "OK    ") + name + "".join(f"\n      {e}" for e in errors[:6]))
    return not errors


def main():
    gui = sys.argv[1] if len(sys.argv) > 1 else str(ROOT / "build" / "neost")
    ok = [run(gui, name, *case) for name, case in CASES.items()]
    print(f"{sum(ok)}/{len(ok)} parcours d'interface")
    return 0 if all(ok) else 1


if __name__ == "__main__":
    sys.exit(main())
