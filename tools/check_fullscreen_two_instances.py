#!/usr/bin/env python3
"""Deux NeoST en même temps (macOS) : celle qu'on voit en plein écran doit sortir par Alt+Entrée.

Le défaut (0.7.9) : une instance passe en plein écran (glfwSetWindowMonitor, GLFW_AUTO_ICONIFY coupé),
puis une seconde instance démarre et prend le clavier. La première reste au-dessus de tout, mais
Alt+Entrée part à la seconde, cachée derrière : le plein écran ne se quitte plus.

Le banc lance deux instances (dossier de configuration isolé chacune, --verbose), envoie Alt+Entrée
à la première par System Events (macOS, accessibilité requise), lance la seconde, puis renvoie
Alt+Entrée à l'application au premier plan. Attendu : la première a quitté le plein écran en perdant
le clavier, et ce qu'on voit au premier plan est ce qui reçoit les touches.
Ne s'adresse qu'aux processus qu'il lance ; refuse d'envoyer une touche si le premier plan n'est pas
le sien. Prend l'écran quelques secondes.

  python3 tools/check_fullscreen_two_instances.py [build/neost]

(c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test (domaine public).
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def osa(script):
    return subprocess.run(["osascript", "-e", script], capture_output=True, text=True, timeout=20, check=True).stdout.strip()


def front_pid():
    return osa('tell application "System Events" to get unix id of first process whose frontmost is true')


def activate(pid):
    osa(f'tell application "System Events" to set frontmost of (first process whose unix id is {pid}) to true')
    time.sleep(1.5)


def alt_enter(expect_pid):
    # Vérifier le destinataire dans le même AppleScript que la frappe.
    sent = osa(f"""tell application "System Events"
        if (unix id of first process whose frontmost is true) is not {expect_pid} then return "skip"
        key code 36 using option down
        return "sent"
    end tell""")
    if sent != "sent":
        raise RuntimeError(f"process {expect_pid} lost focus: no key sent")
    time.sleep(2)


def check_mode(log, expected, label):
    display = [line for line in log.read_text().splitlines() if line.startswith("[display]")]
    modes = [line for line in display if line in ("[display] full screen on", "[display] full screen off")]
    if not modes or modes[-1] != "[display] full screen " + expected:
        raise RuntimeError(f"{label}: expected full screen {expected}, got {display}")


def launch(gui, tmp, name):
    cfg = Path(tmp) / name
    (cfg / "bin").mkdir(parents=True)
    # Copie du binaire : un neost.cfg à côté de l'arbre (<exeDir>/../neost.cfg) ne doit être ni lu ni écrit.
    exe = cfg / "bin" / gui.name
    shutil.copy2(gui, exe)
    log = open(cfg / "log.txt", "w")
    p = subprocess.Popen([str(exe), str(ROOT / "roms" / "etos192uk.img"), "--verbose"], cwd=cfg, stdout=log,
                         stderr=subprocess.STDOUT, env=dict(os.environ, XDG_CONFIG_HOME=str(cfg)))
    time.sleep(5)
    return p, cfg / "log.txt"


def main():
    if sys.platform != "darwin":
        print("SKIP: macOS only")
        return 0
    gui = Path(sys.argv[1] if len(sys.argv) > 1 else ROOT / "build" / "neost").resolve()
    errors = []
    with tempfile.TemporaryDirectory(prefix="neost-two-") as tmp:
        a, log_a = launch(gui, tmp, "a")
        b = None
        try:
            activate(a.pid)
            alt_enter(a.pid)
            check_mode(log_a, "on", "first Alt+Enter")
            alt_enter(a.pid)
            check_mode(log_a, "off", "second Alt+Enter")
            alt_enter(a.pid)
            check_mode(log_a, "on", "third Alt+Enter")
            b, log_b = launch(gui, tmp, "b")
            front = front_pid()
            print(f"front after the second start: {'second' if front == str(b.pid) else 'first' if front == str(a.pid) else front}")
            text_a = log_a.read_text()
            still_full = text_a.count("[display] full screen on") > text_a.count("[display] full screen off")
            print(f"first instance: {'still full screen' if still_full else 'windowed'}; "
                  f"focus lost logged: {'[display] keyboard focus lost (full screen)' in text_a}")
            if still_full and front != str(a.pid):
                errors.append("the first instance covers the screen while the second has the keyboard")
            # Alt+Entrée à ce qu'on voit : l'instance au premier plan doit le recevoir et basculer.
            if front not in (str(a.pid), str(b.pid)):
                raise RuntimeError("another application took focus: no key sent")
            target = int(front)
            got = log_a if target == a.pid else log_b
            alt_enter(target)
            check_mode(got, "off" if target == a.pid and still_full else "on", "front instance")
        finally:
            for p in (a, b):
                if p and p.poll() is None:
                    p.terminate()
                    try:
                        p.wait(timeout=10)
                    except subprocess.TimeoutExpired:
                        p.kill()
        for name in ("a", "b"):
            text = (Path(tmp) / name / "log.txt").read_text(errors="replace")
            print(f"--- {name}:", *[l for l in text.splitlines() if l.startswith("[display]")], sep="\n  ")
    for e in errors:
        print("FAIL:", e)
    if not errors:
        print("PASS: what is in front is what receives Alt+Enter")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
