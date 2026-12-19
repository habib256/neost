#!/usr/bin/env python3
"""Workstation choisie dans le menu d'un paquet, sur un compte neuf : installation, services et persistance.

Le banc monte un paquet macOS factice (NeoST.app/Contents : binaire, EmuTOS, disque de départ de
build/workstation) et un dossier de configuration vide (XDG_CONFIG_HOME, APPDATA). La règle de
util/ConfigPath place alors neost.cfg et les bureaux dans ce dossier, comme pour un paquet installé.

  1. « 1440x900 ocean » dans la palette : le profil s'installe dans <config>/neost/workstations/Ocean
     et démarre jusqu'au bureau FreeMiNT, terminal compris (bash exécute wsboot.sh, XaAES lance
     TOSWIN2), avec NatFeats, presse-papiers, Ethernet, Shared sur P: et,
     sans ROM Roland dans le paquet, le synthé General MIDI intégré. Démarrage accéléré : le
     bureau arrive en moins de temps réel que de temps émulé, le bandeau paraît puis s'efface,
     l'aide s'ouvre. « Shut down workstation » (palette) arrête FreeMiNT : la machine s'éteint
     et le bit « propre » de la FAT de C: est posé.
  2. Une sonde (programme TOS de ce banc, jamais livré) est ajoutée au disque installé : sous
     FreeMiNT, elle crée C:\\PERSIST.TXT et envoie un datagramme par eth0. Arrêt propre.
  3. La sonde retirée, NeoST relancé ouvre le même profil sans le réinstaller : C:\\PERSIST.TXT
     est toujours là, le bureau revient. « Quit NeoST » pose la question ; « Shut down cleanly »
     arrête FreeMiNT puis ferme NeoST, C: reste propre.
  4. Graphite, choisi à son tour, s'installe à côté et démarre en 1920 × 1080.
  5. Sans disque de départ : un dossier qui ne correspond pas n'est jamais remplacé, et
     « Open existing... » ouvre le profil installé.
  6. FreeMiNT en marche, la même question que pour la fermeture garde la reprise d'un état
     (Ctrl+Alt+F7), un TOS déposé sur la fenêtre puis choisi dans « Install a TOS », et les
     réglages appliqués (page Workstation) : « Cancel » n'en exécute aucun ; « Shut down cleanly »
     arrête FreeMiNT puis reprend l'état demandé ; « Power off now » applique le TOS aussitôt.
     Seule cette étape : --only-guards.

  python3 tools/check_workstation_install.py [--gui build/neost] [--starter build/workstation] [--keep DIR]
"""

import argparse
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

from compare_screenshot import _read_ppm
from run_os_judges import MTOOLS_ENV, mget, prg

ROOT = Path(__file__).resolve().parents[1]
VERSION = "1-19-816"
GEM = b"GEM=${SYSDIR}xaaes/xaloader.prg"
PROBE_LINE = b"exec u:/c/persist.prg\r\n"


def palette(text):
    return ["key ctrl+alt+k", "wait 4", f"type {text}", "wait 3", "key enter", "wait 6"]


# Démarrage accéléré : environ 300 tours de boucle jusqu'au bureau (8 s) ; 700 laissent de la marge.
DESKTOP_WAIT = "wait 700"


def shut_down(shot=None):
    """Arrêt propre par la palette : la machine s'éteint, NeoST se ferme 300 tours plus tard."""
    steps = palette("shut down workstation")[:-1] + ["wait 2"]
    if shot:
        steps.append(f"shot {shot}_shutdown")
    return steps + ["wait 60"] + ([f"shot {shot}_off"] if shot else [])


def fat_clean(image):
    """Bit 15 de FAT[1] sur C: : posé au démontage propre, retiré par FreeMiNT au montage
    ([C] FreeMiNT 816d5f70, sys/fatfs.c:5672-5676 et 7830-7834). Partition à l'octet 1024."""
    data = Path(image).read_bytes()
    boot = data[1024:1024 + 512]
    bps, reserved = struct.unpack("<H", boot[11:13])[0], struct.unpack("<H", boot[14:16])[0]
    fat = 1024 + reserved * bps
    return bool(struct.unpack("<H", data[fat + 2:fat + 4])[0] & 0x8000)


def fast_boot(log):
    """Le démarrage accéléré a eu lieu : bureau prêt plus vite que le temps émulé, bandeau vu puis retiré."""
    import re
    ready = re.search(r"desktop ready at frame (\d+): ([\d.]+) s emulated, ([\d.]+) s real \(fast boot\)", log)
    if not ready or float(ready.group(3)) >= float(ready.group(2)):
        raise ValueError(f"no fast boot to the desktop\n{log[-3000:]}")
    shown, hidden = log.find("[workstation] boot banner shown"), log.find("[workstation] boot banner hidden")
    if shown < 0 or hidden < shown:
        raise ValueError("boot banner not shown then hidden")
    print(f"PASS fast boot: desktop at frame {ready.group(1)}, {ready.group(3)} s real for "
          f"{ready.group(2)} s emulated; banner shown then hidden")


def probe_program():
    """C:\\PERSIST.TXT : deux résultats (Fsocket, Fsendto vers 10.0.2.2:9) puis une marque.

    Assemblé ici à la main, sans relocation (adresses relatives au PC). Appels GEMDOS de
    FreeMiNT : Fcreate $3C, Fwrite $40, Fclose $3E, Fsocket $160, Fsendto $169, Pterm0.
    """
    code, fixups, labels = bytearray(), [], {}

    def w(*words):
        for x in words:
            code.extend(struct.pack(">H", x & 0xFFFF))

    def l(x):
        code.extend(struct.pack(">I", x & 0xFFFFFFFF))

    def pcrel(op, label):                  # pea/lea label(pc) : déplacement depuis l'extension
        w(op)
        fixups.append((len(code), label, len(code)))
        w(0)

    def branch(op, label):                 # Bcc.w : déplacement depuis l'adresse + 2
        w(op)
        fixups.append((len(code), label, len(code)))
        w(0)

    w(0x4267); pcrel(0x487A, "name"); w(0x3F3C, 0x003C, 0x4E41, 0x508F)   # Fcreate(name, 0)
    w(0x2E00); branch(0x6B00, "exit")                                     # move.l d0,d7 ; bmi exit
    w(0x42A7); w(0x2F3C); l(2); w(0x2F3C); l(2); w(0x3F3C, 0x0160, 0x4E41, 0x4FEF, 14)   # Fsocket(2, 2, 0)
    w(0x2C00); pcrel(0x47FA, "result"); w(0x2680)                         # d6 = socket ; (a3) = d0
    w(0x4A80); branch(0x6B00, "write")
    w(0x2F3C); l(16); pcrel(0x487A, "addr"); w(0x42A7); w(0x2F3C); l(5); pcrel(0x487A, "payload")
    w(0x3F06, 0x3F3C, 0x0169, 0x4E41, 0x4FEF, 24, 0x2740, 4)              # Fsendto ; 4(a3) = d0
    labels["write"] = len(code)
    pcrel(0x487A, "result"); w(0x2F3C); l(8 + 15); w(0x3F07, 0x3F3C, 0x0040, 0x4E41, 0x4FEF, 12)
    w(0x3F07, 0x3F3C, 0x003E, 0x4E41, 0x588F)                             # Fclose
    labels["exit"] = len(code)
    w(0x4267, 0x4E41)                                                     # Pterm0
    labels["result"] = len(code); code += b"\xff" * 8 + b"NEOST_PERSIST\r\n" + b"\0"
    labels["addr"] = len(code); code += struct.pack(">HHI8x", 2, 9, 0x0A000202)
    labels["name"] = len(code); code += b"C:\\PERSIST.TXT\0"
    labels["payload"] = len(code); code += b"NEOST\0"
    for at, label, base in fixups:
        code[at:at + 2] = struct.pack(">h", labels[label] - base)
    return prg(bytes(code))


def fake_package(base, gui, starter):
    contents = base / "NeoST.app" / "Contents"
    (contents / "MacOS").mkdir(parents=True)
    exe = contents / "MacOS" / gui.name
    shutil.copy2(gui, exe)
    shutil.copytree(ROOT / "roms", contents / "roms", ignore=shutil.ignore_patterns("*.img", "mt32"))
    for rom in (ROOT / "roms").glob("etos*.img"):
        shutil.copy2(rom, contents / "roms" / rom.name)
    if (ROOT / "fonts").is_dir():
        shutil.copytree(ROOT / "fonts", contents / "fonts")
    if starter:
        (contents / "workstation").mkdir()
        for name in ("starter.ini", "starter.lzma"):
            shutil.copy2(starter / name, contents / "workstation" / name)
    return exe


def launch(exe, config, commands, frames, shot=None, extra_env=None):
    args = [str(exe), "--verbose", "--speed", "400", "--run-frames", str(frames)]
    for command in commands + ["state journey-end"]:
        args += ["--heat-at", "60", command]
    if shot:
        args += ["--shot", str(shot)]
    env = dict(os.environ, XDG_CONFIG_HOME=str(config), APPDATA=str(config), TMPDIR=str(config.parent))
    env.update(extra_env or {})
    result = subprocess.run(args, cwd=config.parent, env=env, text=True, errors="replace",
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=900)
    if result.returncode != 0 or "CPU halted" in result.stdout:
        raise ValueError(f"NeoST exit {result.returncode}\n{result.stdout[-3000:]}")
    return result.stdout


def require(log, *texts, absent=()):
    for text in texts:
        if text not in log:
            raise ValueError(f"missing {text!r} in the log\n{log[-3000:]}")
    for text in absent:
        if text in log:
            raise ValueError(f"unexpected {text!r} in the log\n{log[-3000:]}")


def desktop(shot, size):
    width, height, rgb = _read_ppm(shot)
    if (width, height) != size or len(set(rgb[i:i + 3] for i in range(0, len(rgb), 3 * 997))) < 8:
        raise ValueError(f"expected a {size[0]}x{size[1]} desktop, got {width}x{height}")


def terminal(image):
    """Le terminal est livré et bash tourne : wsboot.sh, lancé par bash à chaque démarrage,
    écrit C:\\WSCLIP.CNF (presse-papiers de l'hôte, actif) ; XaAES lance TOSWIN2."""
    bash = mget(str(image), f"mint/{VERSION}/sys-root/bin/bash") or b""
    toswin = mget(str(image), f"mint/{VERSION}/sys-root/opt/GEM/toswin2/toswin2.app") or b""
    clip = (mget(str(image), "wsclip.cnf") or b"").replace(b"\r", b"")
    xa = mget(str(image), f"mint/{VERSION}/xaaes/xa_boot.log") or b""
    if len(bash) < 100000 or not toswin.startswith(b"\x60\x1a"):
        raise ValueError("bash or TOSWIN2 missing from the installed disk")
    if b"u:\\host\\clipbrd" not in clip:
        raise ValueError(f"wsboot.sh did not run under bash: wsclip.cnf={clip!r}")
    if not any(b"autorun" in line and b"toswin2.app" in line.lower() for line in xa.splitlines()):
        raise ValueError("XaAES did not start TOSWIN2")
    print("PASS terminal: bash ran wsboot.sh, XaAES started TOSWIN2")


def mcopy(image, data, name):
    staged = Path(image).with_name(Path(name).name)
    staged.write_bytes(data)
    subprocess.run(["mcopy", "-o", "-i", f"{image}@@1024", str(staged), "::" + name], env=MTOOLS_ENV, check=True)
    staged.unlink()


def check(args, work):
    exe = fake_package(work / "pkg", args.gui.resolve(), args.starter.resolve())
    config = work / "config"
    config.mkdir()
    profile = config / "neost" / "workstations" / "Ocean"
    image = profile / "workstation.img"
    frames = args.frames

    # 1. Installation à la sélection, démarrage accéléré et services, puis arrêt propre.
    log = launch(exe, config, palette("1440x900 ocean") + ["wait 120", "shot " + str(work / "banner"),
                                                           DESKTOP_WAIT, "shot " + str(work / "install")]
                 + shut_down(work / "ocean"), 20000)
    require(log, "[workstation] ws-ocean: installing into", "[workstation] ws-ocean installed in",
            "[workstation] ws-ocean started in the current window",
            "services: NatFeats, clipboard, Ethernet (NAT), HostFS P: (read/write), MIDI (built-in GM synth)")
    for name in ("workstation.img", "etos512us.img", "workstation.ini", "README.txt"):
        if not (profile / name).is_file():
            raise ValueError(f"{profile / name} was not installed")
    if not (profile / "Shared").is_dir() or list(profile.parent.glob(".neost-install-*")):
        raise ValueError("Shared missing or an install folder left behind")
    if "source=package" not in (profile / "workstation.ini").read_text(encoding="ascii"):
        raise ValueError("unexpected manifest")
    fast_boot(log)
    require(log, "[workstation] FreeMiNT shut down cleanly", "[main] --run-frames: Workstation powered off, quitting")
    if not fat_clean(image):
        raise ValueError("C: not marked clean after the shutdown")
    print("PASS shut down from the palette: FreeMiNT halted, machine off, C: marked clean")
    if b"Launch shell" not in (mget(str(image), f"mint/{VERSION}/xaaes/xa_boot.log") or b""):
        raise ValueError("TeraDesk was not launched")
    print("PASS install from the starter disk, FreeMiNT desktop 1440x900, services on")
    terminal(image)

    # 2. Sonde : un fichier créé sous FreeMiNT, et eth0 configurée par mint.cnf.
    cnf_name = f"mint/{VERSION}/mint.cnf"
    cnf = mget(str(image), cnf_name)
    if not cnf or cnf.count(GEM) != 1:
        raise ValueError("unexpected mint.cnf on the installed disk")
    mcopy(image, probe_program(), "persist.prg")
    mcopy(image, cnf.replace(GEM, PROBE_LINE + GEM), cnf_name)
    log = launch(exe, config, palette("1440x900 ocean") + [DESKTOP_WAIT] + shut_down(), 20000)
    require(log, "[workstation] ws-ocean started in the current window", "[workstation] FreeMiNT shut down cleanly",
            absent=("installing into",))
    if not fat_clean(image):
        raise ValueError("C: not marked clean after the second shutdown")
    created = mget(str(image), "PERSIST.TXT") or b""
    if not created.endswith(b"NEOST_PERSIST\r\n") or len(created) != 23:
        raise ValueError(f"the probe did not create C:\\PERSIST.TXT: {created!r}")
    socket, sent = struct.unpack(">ii", created[:8])
    if socket < 0 or sent != 5:
        raise ValueError(f"eth0 not usable from FreeMiNT: Fsocket={socket} Fsendto={sent}")
    print(f"PASS file created under FreeMiNT on C:, UDP datagram sent on eth0 (socket {socket})")

    # 3. Sonde retirée : NeoST relancé rouvre le profil, le fichier a survécu.
    mcopy(image, cnf, cnf_name)
    subprocess.run(["mdel", "-i", f"{image}@@1024", "::persist.prg"], env=MTOOLS_ENV, check=True)
    log = launch(exe, config, palette("1440x900 ocean") + [DESKTOP_WAIT, "shot " + str(work / "again")]
                 + palette("quit neost")[:-1] + ["wait 4", "shot " + str(work / "close"),
                                                 "item NeoST Workstation is running>Shut down cleanly",
                                                 "click left", "wait 600"], 20000)
    require(log, "[workstation] ws-ocean started in the current window",
            "[workstation] FreeMiNT shut down cleanly", absent=("installing into", "--run-frames: Workstation powered off"))
    if (mget(str(image), "PERSIST.TXT") or b"") != created:
        raise ValueError("C:\\PERSIST.TXT did not survive the restart")
    if not fat_clean(image):
        raise ValueError("C: not marked clean after Quit, Shut down cleanly")
    print("PASS C:\\PERSIST.TXT survives a clean shutdown and a restart; Quit asks, shuts down cleanly, closes NeoST")

    # 4. Graphite par le menu, dans le même compte : second profil, 1920x1080.
    graphite = config / "neost" / "workstations" / "Graphite"
    log = launch(exe, config, palette("1920x1080 graphite") + ["wait 200"], frames, work / "graphite.ppm")
    require(log, "[workstation] ws-graphite installed in", "[workstation] ws-graphite started in the current window")
    if not (graphite / "workstation.img").is_file():
        raise ValueError("Graphite was not installed")
    desktop(work / "graphite.ppm", (1920, 1080))
    terminal(graphite / "workstation.img")
    print("PASS Graphite from the menu: installed, FreeMiNT desktop 1920x1080")

    # 5. Paquet sans disque de départ : rien n'est remplacé, « Open existing... » ouvre le profil.
    bare = fake_package(work / "bare", args.gui.resolve(), None)
    config2 = work / "bare" / "config"
    config2.mkdir()
    foreign = config2 / "neost" / "workstations" / "Graphite"
    foreign.mkdir(parents=True)
    (foreign / "notes.txt").write_text("not a Workstation\n")
    log = launch(bare, config2, palette("1920x1080 graphite") + ["inwin Install Workstation", "wait 2"]
                 + ["item Install Workstation>Close", "wait 2", "click left", "wait 6"]
                 + palette("1440x900 ocean") + ["inwin Install Workstation", "wait 2",
                                                "item Install Workstation>Open existing...", "wait 2",
                                                "click left", "wait 30"],
                 400, extra_env={"NEOST_OPEN_FILE": str(profile / "workstation.ini")})
    require(log, "[workstation] ws-graphite: profile incomplete or does not match",
            "[workstation] ws-ocean: not installed", f"[workstation] ws-ocean: using {profile}",
            "[workstation] ws-ocean started in the current window", absent=("installing into",))
    if sorted(p.name for p in foreign.iterdir()) != ["notes.txt"]:
        raise ValueError("a foreign folder was changed")
    print("PASS existing folder kept, Open existing... starts an installed Workstation")


def guards(args, work):
    exe = fake_package(work / "pkg", args.gui.resolve(), args.starter.resolve())
    config = work / "config"
    config.mkdir()
    image = config / "neost" / "workstations" / "Ocean" / "workstation.img"
    # TOS déposé : EmuTOS 192 Ko au dernier octet changé (absent des roms/ du paquet).
    tos = work / "dropped.img"
    data = bytearray((ROOT / "roms" / "etos192uk.img").read_bytes())
    data[-1] ^= 1
    tos.write_bytes(bytes(data))
    env = {"NEOST_OPEN_FILE": str(tos)}
    ask = "NeoST Workstation is running>"
    log = launch(exe, config, palette("1440x900 ocean") + [DESKTOP_WAIT]
                 + ["key ctrl+alt+f7", "wait 4", "shot " + str(work / "q_state"), f"item {ask}Cancel", "click left", "wait 6"]
                 + ["key ctrl+alt+o", "wait 10", "item Install a TOS>ST", "click left", "wait 4",
                    "shot " + str(work / "q_rom"), f"item {ask}Cancel", "click left", "wait 6"]
                 + palette("workstation") + ["item Configuration>NatFeats", "wait 2", "click left", "wait 6",
                                             "item Configuration>*Apply and restart", "wait 2", "click left", "wait 6",
                                             "shot " + str(work / "q_apply"), f"item {ask}Cancel", "click left", "wait 6"]
                 + palette("close configuration")
                 + ["key ctrl+alt+f7", "wait 4", f"item {ask}Shut down cleanly", "click left", "wait 600"],
                 20000, extra_env=env)
    require(log, "[workstation] state load requested while FreeMiNT runs: asking",
            "[workstation] TOS change requested while FreeMiNT runs: asking",
            "[workstation] settings applied requested while FreeMiNT runs: asking",
            "[workstation] FreeMiNT shut down cleanly", "[state] load ",
            absent=("[workstation] settings applied; restarting machine", "| machine st |"))
    if log.count("[workstation] state load requested while FreeMiNT runs: asking") != 2:
        raise ValueError("Ctrl+Alt+F7 did not ask twice")
    if log.count("[state] load ") != 1 or log.find("[state] load ") < log.find("[workstation] FreeMiNT shut down cleanly"):
        raise ValueError("the state was loaded before the clean shutdown, or more than once")
    if not fat_clean(image):
        raise ValueError("C: not marked clean after Load state, Shut down cleanly")
    print("PASS Load state, a dropped TOS and Apply ask first; Cancel keeps FreeMiNT running; "
          "Shut down cleanly then loads the state, C: clean")
    log = launch(exe, config, palette("1440x900 ocean") + [DESKTOP_WAIT]
                 + ["key ctrl+alt+o", "wait 10", "item Install a TOS>ST", "click left", "wait 4",
                    f"item {ask}Power off now", "click left", "wait 60"], 20000, extra_env=env)
    require(log, "[workstation] TOS change requested while FreeMiNT runs: asking",
            "[workstation] powered off without a clean shutdown", "dropped.img (192 KB", "| machine st |")
    print("PASS a dropped TOS, Power off now: the machine restarts on that TOS at once")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--gui", type=Path, default=ROOT / "build" / ("neost.exe" if os.name == "nt" else "neost"))
    parser.add_argument("--starter", type=Path, default=ROOT / "build" / "workstation")
    parser.add_argument("--frames", type=int, default=4200)
    parser.add_argument("--keep", type=Path, help="new directory that keeps the package, profile and captures")
    parser.add_argument("--only-guards", action="store_true", help="step 6 only: Load state, TOS and Apply ask first")
    args = parser.parse_args()
    if not (args.starter / "starter.lzma").is_file():
        print(f"SKIP: no starter disk in {args.starter} (python3 tools/build_workstation_starter.py)")
        return 0
    for tool in ("mcopy", "mdel"):
        if not shutil.which(tool):
            print(f"SKIP: {tool} missing (mtools)")
            return 0
    try:
        if args.keep:
            args.keep.mkdir(parents=True)
            (guards if args.only_guards else check)(args, args.keep.resolve())
        else:
            with tempfile.TemporaryDirectory(prefix="neost-ws-install-") as directory:
                (guards if args.only_guards else check)(args, Path(directory).resolve())
                if not args.only_guards:
                    guard_dir = Path(directory) / "guards"
                    guard_dir.mkdir()
                    guards(args, guard_dir.resolve())
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
