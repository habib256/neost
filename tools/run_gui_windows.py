#!/usr/bin/env python3
"""Fenêtres d'information, palette de commandes et dispositions du GUI, pilotées à la souris et au clavier.

Le harnais --heat-at clique chaque élément à sa place, par son libellé ; un élément introuvable fait échouer le
script. Vérifie donc qu'une action trouvée a son effet : la ROM choisie est chargée, un niveau basculé propose
le retour, un accent change sans casser la trame.

  python3 tools/run_gui_windows.py [build/neost]

(c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test (domaine public).
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ROM = "roms/etos256fr.img"


def palette(text):
    """Ouvre la palette, tape, valide : Ctrl+Alt+K vient du rappel clavier du GUI."""
    return ["key ctrl+alt+k", "wait 4", f"type {text}", "wait 3", "key enter", "wait 6"]


def click(item):
    return [f"item {item}", "wait 2", "click left", "wait 6"]


OPEN_PADLOCK = "Disk Library>\uf3c1###WriteProtect"
CLOSED_PADLOCK = "Disk Library>\uf023###WriteProtect"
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
    "workstation": (palette("workstation") + click("Configuration>NatFeats") +
                    click("Configuration>fVDI virtual display") +
                    click("Configuration>*Apply and restart") +
                    ["item Configuration>Mount HostFS at P:", "wait 2"],
                    ["[workstation] settings applied; restarting machine"], []),
    "workstation-hostfs": (palette("workstation") + click("Configuration>Mount HostFS at P:") +
                           click("Configuration>##hostfs-directory") + ["type {hostfs}", "wait 4"] +
                           click("Configuration>*Apply and restart") +
                           click("Configuration>Allow HostFS writes") +
                           click("Configuration>*Apply and restart"),
                           ["[workstation] HostFS on P: (read-only)", "[workstation] HostFS on P: (read/write)"], []),
    "workstation-model-menu": (palette("1440x900 ocean") + ["inwin Install Workstation", "wait 2"] +
                               click("Install Workstation>Copy install command") +
                               click("Install Workstation>Close") +
                               palette("1920x1080 graphite") + ["inwin Install Workstation", "wait 2"] +
                               click("Install Workstation>Close"),
                               ["[workstation] ws-ocean: not installed", "[workstation] ws-graphite: not installed"],
                               ["[main] model ws-"]),
    "escape-closes-palette": (["key ctrl+alt+k", "wait 4", "type zzz", "wait 3", "key escape", "wait 4"]
                              + palette("open about") + ["item about>*Copy for a bug report", "wait 2"], [], []),
    "open-and-start": (["key ctrl+alt+o", "wait 10"], ["[open]", "opened_a.msa"], ["No file chooser"]),
    "states-and-screenshot": (palette("state in slot 2") + palette("from slot 2") + palette("from slot 7")
                              + ["key ctrl+alt+s", "wait 4"] + palette("open saved states")
                              + click("states>*Save in 2") + ["inwin Replace", "wait 2"]
                              + click("Replace a state>Save over it") + palette("open messages")
                              + ["item messages>Clear", "wait 2"],
                              ["save OK", "load OK", "This slot is empty", "[shot]"], []),
    "welcome-demo": (palette("open welcome") + click("welcome>*The Cuddly Demos") + ["wait 20"],
                     ["model 1040st: st, 1m, etos192uk.img"], []),
    # Un état fait sur le modèle de départ, rechargé depuis une Mega STE : refusé, puis accepté machine refaite.
    "state-from-another-machine": (palette("state in slot 4") + palette("mega ste") + ["wait 30"] + palette("from slot 4")
                                   + click("Another machine>Switch and load") + ["wait 20"],
                                   ["model megaste", "slot 4 needs another setup", "load OK"], []),
    "record-video": (["key ctrl+alt+v", "wait 120", "key ctrl+alt+v", "wait 6"], ["[rec] saved"], []),
    "find-a-setting": (palette("open configuration") + ["item Configuration>##cfgsearch", "wait 2", "click left", "wait 2",
                                                        "type scanlines", "wait 4"] + click("CRT look")
                       + ["item Configuration>*Auto zoom", "wait 2"], [], []),
    "rewind-timeline": (palette("open rewind") + click("rewind>Keep the last moments in memory") + ["wait 260",
                        "item rewind>##timeline", "wait 3", "click left", "wait 6"], ["[rewind] Back"], []),
    # À l'arrêt l'émulation n'avance plus, seules les trames de l'interface comptent : le script finit par la reprise.
    "memory-find": (palette("open memory") + click("Memory (hex)>##memfind")
                    + ["type ????", "wait 3", "key enter", "wait 4", "state first-match"]
                    + click("Memory (hex)>Find next"),
                    ["mark=$000000/2", "mark=$000001/2"], []),
    "debugger-margin": (palette("debug layout") + ["wait 30", "key ctrl+alt+p", "wait 5", "key ctrl+alt+n", "wait 5",
                        "item Debugger>Step Over", "wait 2", "item Debugger>Step Out", "wait 2", "item ##margin", "wait 2", "click left", "wait 3", "click left", "wait 3", "key ctrl+alt+p", "wait 5"],
                        [], []),
    "debugger-condition": (palette("debug layout") + ["wait 30", "key ctrl+alt+p", "wait 5",
                            "item ##margin", "wait 2", "click right", "wait 3"]
                           + click("Breakpoint condition...") + click("Breakpoint condition>Hex value (unsigned)")
                           + ["key ctrl+a", "type 2A", "wait 3"] + click("Breakpoint condition>Apply")
                           + ["state condition-applied"] + click("##margin") + ["key ctrl+alt+p", "wait 5"],
                           ["state condition-applied", "bp=1"], []),
    "choose-a-pad": (palette("open joysticks") + click("Joystick>Choose a pad for port 1") + click("Joystick>Cancel")
                     + ["item Joystick>Choose a pad for port 1", "wait 2"], [], []),
    # Deux disquettes « _a » et « _b » : la suivante, puis le retour à la première.
    "next-disk": (["key ctrl+alt+o", "wait 10", "key ctrl+alt+d", "wait 8", "key ctrl+alt+d", "wait 8"],
                  ["[disks] 1 of 2: opened_a.msa", "[disks] 2 of 2: opened_b.msa"], []),
    "click-gives-the-mouse": (["inwin Atari ST Screen", "wait 3", "click left", "wait 8", "key ctrl+alt+g", "wait 5"]
                              + palette("open messages") + ["item messages>Clear", "wait 2"],
                              ["[mouse] captured", "[mouse] released"], []),
    "library-detail": (["key ctrl+alt+o", "wait 60"] + palette("close configuration")
                       + ["item Disk Library>##DiskLibrarySearch", "wait 2", "click left", "wait 2", "type cuddly_demos", "wait 4",
                          "item ##Name", "wait 2", "click left", "wait 4", "item Insert in B", "wait 2"], ["[open]"], []),
    "game-setup": (["key ctrl+alt+o", "wait 60"] + palette("close configuration")
                   + click("Disk Library>##DiskLibrarySearch") + ["type opened_a", "wait 6"]
                   + click("Disk Library>##Name") + click("This game won't start")
                   + click("STE / 1 MB / PAL / EmuTOS / etos256uk.img") + ["wait 20"],
                   ["[open]", "etos256uk.img", "live reconfigure"], []),
    "mounted-media-lock": (["key ctrl+alt+o", "wait 60"] + palette("close configuration")
                           + click(OPEN_PADLOCK) + click("Disk Library>Boot A:")
                           + click(CLOSED_PADLOCK) + ["item " + OPEN_PADLOCK, "wait 2"]
                           + click("Disk Library>##DiskLibrarySearch") + ["type opened_b", "wait 4"]
                           + click("Disk Library>##Name") + click("Insert in B")
                           + click(CLOSED_PADLOCK) + ["item " + CLOSED_PADLOCK, "wait 2",
                                                      "item " + OPEN_PADLOCK, "wait 2"], ["[open]"], []),
}
# Trames émulées, en temps réel : les parcours longs d'abord nommés, 420 pour les autres.
FRAMES = {"rewind-timeline": 700, "states-and-screenshot": 700, "state-from-another-machine": 700, "library-detail": 520,
          "record-video": 520, "game-setup": 650, "mounted-media-lock": 520,
          # Le rendu logiciel sous Xvfb peut présenter moins de trames que l’Atari en 4K.
          "interface-zoom": 1200}
WORKERS = 4
# Échecs que le parcours provoque exprès.
EXPECTED_FAILED = ("This slot is empty",)


def run(gui, name, commands, expected, forbidden):
    args = [gui, ROM, "--no-config", "--verbose", "--run-frames", str(FRAMES.get(name, 420))]
    with tempfile.TemporaryDirectory(prefix="neost-gui-windows-") as tmp:
        hostfs = Path(tmp) / "share"
        if name == "workstation-hostfs":
            hostfs.mkdir()
        for command in commands + ["state journey-end"]:                    # une commande due attend la fin de la précédente
            args += ["--heat-at", "60", command.replace("{hostfs}", str(hostfs))]
        cwd = ROOT
        disk_dir = Path(tmp)
        if name == "workstation-model-menu":
            # Isoler la recherche des profils pour tester l'aide sans les installations locales.
            cwd = disk_dir
            copy = cwd / Path(gui).name
            shutil.copy2(Path(gui).resolve(), copy)
            args[:2] = [str(copy), str(ROOT / ROM)]
        if name in ("mounted-media-lock", "game-setup"):
            # La bibliothèque doit indexer les copies inscriptibles du banc.
            cwd = disk_dir
            disk_dir /= "disks"
            disk_dir.mkdir()
            if name == "game-setup":
                (cwd / "roms").mkdir()
                shutil.copy(ROOT / "roms" / "etos256uk.img", cwd / "roms")
            args[:2] = [str(Path(gui).resolve()), str(ROOT / ROM)]
        disk = disk_dir / "opened_a.msa"             # une copie : l'émulateur écrit dans l'image montée
        shutil.copy(ROOT / "disks" / "etalons" / "cuddly_demos.msa", disk)
        second = shutil.copy(disk, disk.with_name("opened_b.msa"))
        if name == "mounted-media-lock":
            Path(second).chmod(0o400)
        done = subprocess.run(args, cwd=cwd, capture_output=True, text=True, timeout=180,
                              env=dict(os.environ, XDG_CONFIG_HOME=tmp, TMPDIR=tmp, NEOST_OPEN_FILE=str(disk)))
        shots = list(Path(tmp).glob("neost-harness/screenshots/*.png"))
        videos = list(Path(tmp).glob("neost-harness/recordings/*.avi"))
        video = videos[0].read_bytes() if len(videos) == 1 else b""
        states = sorted(p.name for p in Path(tmp).glob("neost-harness/states/*"))
    log = done.stderr + done.stdout
    errors = [l for l in log.splitlines() if "FAILED" in l and not any(e in l for e in EXPECTED_FAILED)]
    if "[harness] offscreen rendering, virtual audio" not in log:
        errors.append("le harnais n'a pas activé le rendu hors écran")
    if done.returncode:
        errors.append(f"code {done.returncode}")
    if "journey-end" not in log.replace("script: state journey-end", ""):
        errors.append("le run s'est terminé avant la fin du script : allonger FRAMES")
    errors += [f"absent : {t}" for t in expected if t not in log]
    if name == "states-and-screenshot":
        if len(shots) != 1:
            errors.append(f"captures d'écran : {len(shots)} au lieu de 1")
        if states != ["slot2.state", "slot2.state.cfg", "slot2.state.png", "slot2.state.txt"]:
            errors.append(f"fichiers d'états : {states}")
        if log.count("save OK") != 2:
            errors.append("remplacer l'emplacement 2 n'a rien écrit")
    if name == "record-video":
        # RIFF complet, et des images non vides : plus d'une trame sur deux porte un JPEG entier.
        if video[:4] != b"RIFF" or int.from_bytes(video[4:8], "little") != len(video) - 8:
            errors.append(f"AVI absent ou tronqué ({len(video)} octets)")
        elif video.count(b"\xff\xd8\xff") < int.from_bytes(video[48:52], "little") // 2 or video.count(b"\xff\xd8\xff") < 30:
            errors.append("AVI presque sans image")
    errors += [f"présent : {t}" for t in forbidden if t in log]
    print(("ÉCHEC " if errors else "OK    ") + name + "".join(f"\n      {e}" for e in errors[:6]))
    return not errors


def labels_exist():
    """La recherche de Configuration cite des libellés : chacun doit encore s'afficher quelque part."""
    index = (ROOT / "src/gui/SettingsIndex.hpp").read_text()
    labels = re.findall(r'\{kCfg\w+, "([^"]+)"', index)
    code = "".join((ROOT / "src/gui" / f).read_text() for f in ("ConfigWindow.cpp", "MediaPages.cpp", "CrtUi.cpp"))
    lost = [l for l in labels if l not in code]
    print(("ÉCHEC " if lost or len(labels) < 30 else "OK    ") + f"settings-index ({len(labels)} libellés)"
          + "".join(f"\n      absent : {l}" for l in lost))
    return not lost and len(labels) >= 30


def interface_zoom(gui, initial):
    submenu = click("Display") + click("Interface")
    commands = ["state zoom-initial"] + submenu + click("Zoom in") + ["state zoom-increased"]
    commands += submenu + click("Zoom out") + ["state zoom-restored"]
    commands += submenu + ["item ##uiscale", "wait 2", "drag left 680 0 8", "wait 6", "state zoom-maximum"]
    commands += ["key ctrl+alt+0", "wait 6", "state zoom-reset"]
    commands += submenu + click("Zoom in") + submenu + click("Reset to 100 %") + ["state zoom-menu-reset"]
    expected = [f"state {tag}: ui={scale} " for tag, scale in (
        ("zoom-initial", initial), ("zoom-increased", initial + 10),
        ("zoom-restored", initial), ("zoom-maximum", 600),
        ("zoom-reset", 100), ("zoom-menu-reset", 100),
    )]
    return run(gui, "interface-zoom", commands, expected, [])


def main():
    gui = sys.argv[1] if len(sys.argv) > 1 else str(ROOT / "build" / "neost")
    if len(sys.argv) == 4 and sys.argv[2] == "--interface-zoom":
        return 0 if interface_zoom(gui, int(sys.argv[3])) else 1
    ok = [labels_exist()]
    with ThreadPoolExecutor(WORKERS) as pool:
        ok += pool.map(lambda item: run(gui, item[0], *item[1]), CASES.items())
    print(f"{sum(ok)}/{len(ok)} parcours d'interface")
    return 0 if all(ok) else 1


if __name__ == "__main__":
    sys.exit(main())
