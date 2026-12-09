#!/usr/bin/env python3
# Démarre Linux/m68k (linux/hd/) sur un Falcon030, un Falcon à 68040 ou un TT030.
#
#   python3 tools/run_linux.py falcon030          # GUI : on voit Linux démarrer
#   python3 tools/run_linux.py tt --check         # headless : vérifie /init + framebuffer
#   python3 tools/run_linux.py all --check        # les trois machines
#
# Le GUI tourne sur une configuration ISOLÉE (XDG_CONFIG_HOME temporaire) : le neost.cfg
# de l'utilisateur n'est ni lu ni écrit, et le lecteur C: est protégé en écriture. ataboot
# est lancé par --auto (les TOS d'origine ne lancent pas le dossier AUTO d'un C: émulé).
#
# Les mémoires sont celles de machines qui ont existé :
#   falcon030 : Falcon030 de série au maximum, 14 Mio de ST-RAM, 68882 dans son support.
#   falcon040 : Falcon030 + Afterburner040 (68040 à 32 MHz), 14 Mio + 64 Mio de FastRAM.
#               NeoST modélise un 68040 générique, pas la carte (docs/FALCON_BRINGUP.md).
#   tt        : TT030 à 10 Mio de ST-RAM (le maximum) et la carte TT-RAM Atari de 16 Mio.
# Le noyau Debian générique (7,3 Mio) ne tient pas dans 14 Mio : linux/hd porte le noyau
# allégé d'Hatari (4 Mio), cf. linux/README.md.
import argparse
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HD = ROOT / "linux" / "hd"
AUTO = r"C:\ATABOOT.TTP"

MACHINES = {
    "falcon030": {
        "label": "Falcon030, 14 MB ST-RAM, 68882",
        "roms": ["tos404.img", "tos402.img", "etos512us.img"],
        "args": ["--machine", "falcon", "--mem", "14m", "--fpu", "68882"],
        "cfg": {"machine": "falcon", "mem": "14m", "tt_ram": "0", "fpu": "1", "fpu_model": "68882",
                "falcon_cpu": "68030", "falcon_cpu_mhz": "16", "falcon_monitor": "vga", "mono": "0"},
        "frames": 20000,
    },
    "falcon040": {
        # TOS 4.04 s'arrête sur le 68040 (PMOVE du 68030) : EmuTOS est la ROM de ce profil.
        "label": "Falcon030 + 68040 at 32 MHz, 14 MB ST-RAM + 64 MB FastRAM",
        "roms": ["etos512us.img", "etos512fr.img"],
        "args": ["--machine", "falcon", "--falcon-cpu", "68040", "--falcon-cpu-mhz", "32",
                 "--mem", "14m", "--tt-ram", "64m"],
        "cfg": {"machine": "falcon", "mem": "14m", "tt_ram": "64m", "fpu": "0",
                "falcon_cpu": "68040", "falcon_cpu_mhz": "32", "falcon_monitor": "vga", "mono": "0"},
        "frames": 12000,
    },
    "tt": {
        "label": "TT030, 10 MB ST-RAM + 16 MB TT-RAM",
        "roms": ["tos306uk.img", "tos306de.img", "etos512us.img"],
        "args": ["--machine", "tt", "--mem", "10m", "--tt-ram", "16m"],
        "cfg": {"machine": "tt", "mem": "10m", "tt_ram": "16m", "mono": "0"},
        "frames": 12000,
    },
}


def pick_rom(name: str) -> Path:
    for r in MACHINES[name]["roms"]:
        p = ROOT / "roms" / r
        if p.is_file():
            return p
    sys.exit(f"{name}: no ROM found among roms/{', roms/'.join(MACHINES[name]['roms'])}")


def run_gui(name: str) -> int:
    m = MACHINES[name]
    rom = pick_rom(name)
    gui = ROOT / "build" / "neost"
    if not gui.is_file():
        sys.exit(f"{gui} missing: cmake --build build --target neost")
    with tempfile.TemporaryDirectory(prefix="neost-linux-") as tmp:
        cfgdir = Path(tmp) / "neost"
        cfgdir.mkdir()
        cfg = {"rom": str(rom), "disk": "", "diskb": "", "gemdos": str(HD), "gemdos_ro": "1",
               "midi_out_port": "0", **m["cfg"]}
        (cfgdir / "neost.cfg").write_text("".join(f"{k}={v}\n" for k, v in cfg.items()))
        print(f"{name}: {m['label']}, {rom.name}; Linux boots in about a minute")
        env = dict(os.environ, XDG_CONFIG_HOME=tmp)
        return subprocess.call([str(gui), "--auto", AUTO], cwd=ROOT, env=env)


def run_check(name: str, frames: int, keep: Path | None) -> bool:
    m = MACHINES[name]
    rom = pick_rom(name)
    headless = ROOT / "build" / "neost-headless"
    with tempfile.TemporaryDirectory(prefix="neost-linux-check-") as tmp:
        hd = Path(tmp) / "hd"
        shutil.copytree(HD, hd)                     # le harnais ne touche jamais linux/hd
        args = (hd / "BOOTARGS").read_text().strip()
        (hd / "BOOTARGS").write_text("debug=par " + args if "debug=" not in args else args)
        log, shot = Path(tmp) / "kernel.log", Path(tmp) / "screen.ppm"
        cmd = [str(headless), str(rom), *m["args"], "--gemdos", str(hd), "--auto", AUTO,
               "--printer", str(log), "--frames", str(frames), "--screenshot", str(shot)]
        subprocess.run(cmd, cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        text = log.read_text(errors="replace").replace("\r", "") if log.exists() else ""
        size = shot.read_bytes().split(maxsplit=3)[1:3] if shot.exists() else [b"?", b"?"]
        ok_init = "Run /init as init process" in text
        ok_fb = "frame buffer device" in text or "atafb" in text
        bad = [l for l in text.splitlines() if "Kernel panic" in l or "Oops" in l]
        ok = ok_init and ok_fb and not bad
        print(f"{name:10} {'PASS' if ok else 'FAIL'}  {rom.name}, screen {size[0].decode()}x{size[1].decode()}, "
              f"/init {'reached' if ok_init else 'NOT reached'}, framebuffer {'up' if ok_fb else 'absent'}")
        for l in bad[:3]:
            print("           " + l)
        if keep:
            keep.mkdir(parents=True, exist_ok=True)
            shutil.copy(log, keep / f"{name}.log") if log.exists() else None
            shutil.copy(shot, keep / f"{name}.ppm") if shot.exists() else None
        return ok


def main() -> int:
    ap = argparse.ArgumentParser(description="Boot Linux/m68k on NeoST (linux/hd).")
    ap.add_argument("machine", choices=[*MACHINES, "all"])
    ap.add_argument("--check", action="store_true", help="headless: verify /init and the framebuffer")
    ap.add_argument("--frames", type=int, help="headless frame budget (default per machine)")
    ap.add_argument("--keep", type=Path, help="with --check: copy kernel logs and screenshots here")
    a = ap.parse_args()
    names = list(MACHINES) if a.machine == "all" else [a.machine]
    if not a.check:
        if len(names) > 1:
            ap.error("the GUI starts one machine: falcon030, falcon040 or tt")
        return run_gui(names[0])
    results = [run_check(n, a.frames or MACHINES[n]["frames"], a.keep) for n in names]
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
