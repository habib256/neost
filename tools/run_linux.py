#!/usr/bin/env python3
# Démarre Linux/m68k (linux/hd/) sur un Falcon030, un Falcon à 68040 ou un TT030.
#
#   python3 tools/run_linux.py falcon030          # GUI : on voit Linux démarrer
#   python3 tools/run_linux.py tt --check         # headless : vérifie /init + framebuffer
#   python3 tools/run_linux.py all --check        # les trois machines
#   python3 tools/run_linux.py falcon030 --net    # GUI + réseau : SSH sur 127.0.0.1:2222
#   python3 tools/run_linux.py tt --net --check   # headless : se connecte en SSH, lance uname
#   python3 tools/run_linux.py falcon030 --net --serve   # headless, tourne jusqu'à Ctrl-C
#   python3 tools/run_linux.py ssh 'cat /proc/cpuinfo'   # commande dans l'Atari (root, sans mot de passe)
#
# --net : interface Ethernet NatFeat (CONFIG_NFETH), servie par interruption. Linux ne voit
# pas le lecteur GEMDOS : linux/hd est donc copié sur une image disque FAT16 temporaire (IDE
# sur le Falcon, SCSI sur le TT), qu'EmuTOS monte en C: et dont il lance AUTO\ATABOOT.PRG.
# /init configure eth0 (10.0.2.15) et démarre Dropbear depuis /dev/sda1 (linux/hd/SSH) ;
# le NAT de NeoST publie le port 22 sur 127.0.0.1 seulement.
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
SSH_PORT = 2222
# --net démarre sur disque : seul EmuTOS monte une partition sans pilote (TOS 4.04 et
# 3.06 n'en ont pas en ROM, tools/make_hd_image.py).
NET_ROMS = ["etos512us.img", "etos512fr.img"]

MACHINES = {
    "falcon030": {
        "label": "Falcon030, 14 MB ST-RAM, 68882",
        "roms": ["tos404.img", "tos402.img", "etos512us.img"],
        "args": ["--machine", "falcon", "--mem", "14m", "--fpu", "68882"],
        "cfg": {"machine": "falcon", "mem": "14m", "tt_ram": "0", "fpu": "1", "fpu_model": "68882",
                "falcon_cpu": "68030", "falcon_cpu_mhz": "16", "falcon_monitor": "vga", "mono": "0"},
        "frames": 20000,
        "disk": "ide",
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
        "disk": "ide",
    },
    "tt": {
        "label": "TT030, 10 MB ST-RAM + 16 MB TT-RAM",
        "roms": ["tos306uk.img", "tos306de.img", "etos512us.img"],
        "args": ["--machine", "tt", "--mem", "10m", "--tt-ram", "16m"],
        "cfg": {"machine": "tt", "mem": "10m", "tt_ram": "16m", "mono": "0"},
        "frames": 12000,
        "disk": "scsi",
    },
}


def pick_rom(name: str, net: bool = False) -> Path:
    for r in (NET_ROMS if net else MACHINES[name]["roms"]):
        p = ROOT / "roms" / r
        if p.is_file():
            return p
    sys.exit(f"{name}: no ROM found among roms/{', roms/'.join(NET_ROMS if net else MACHINES[name]['roms'])}")


def make_disk(tmp: Path, debug: bool) -> Path:
    """linux/hd sur une image FAT16 (copie : linux/hd n'est jamais écrit), ataboot en AUTO."""
    src = tmp / "c"
    shutil.copytree(HD, src)
    (src / "AUTO").mkdir()
    shutil.copy(HD / "ATABOOT.TTP", src / "AUTO" / "ATABOOT.PRG")
    args = (HD / "BOOTARGS").read_text().strip()
    if debug and "debug=" not in args:
        args = "debug=par " + args
    # ataboot lit BOOTARGS dans le dossier courant : la racine ou AUTO selon le TOS
    for d in (src, src / "AUTO"):
        (d / "BOOTARGS").write_text(args + "\n")
    img = tmp / "linux.img"
    subprocess.run([sys.executable, str(ROOT / "tools" / "make_hd_image.py"), str(src), str(img),
                    "--size-mb", "32", "--no-driver"], check=True, stdout=subprocess.DEVNULL)
    return img


def ssh_cmd(port: int, command: str) -> list[str]:
    return ["ssh", "-p", str(port), "-o", "StrictHostKeyChecking=no", "-o", "UserKnownHostsFile=/dev/null",
            "-o", "LogLevel=ERROR", "-o", "PubkeyAuthentication=no", "-o", "ConnectTimeout=180",
            "root@127.0.0.1", command]


def run_ssh(port: int, command: str, timeout: int = 600) -> subprocess.CompletedProcess:
    """root sans mot de passe (dropbear -B) : SSH_ASKPASS rend un mot de passe vide."""
    with tempfile.TemporaryDirectory(prefix="neost-ssh-") as tmp:
        askpass = Path(tmp) / "askpass.sh"
        askpass.write_text("#!/bin/sh\necho\n")
        askpass.chmod(0o700)
        env = dict(os.environ, SSH_ASKPASS=str(askpass), SSH_ASKPASS_REQUIRE="force")
        return subprocess.run(ssh_cmd(port, command), env=env, stdin=subprocess.DEVNULL,
                              capture_output=True, text=True, timeout=timeout)


def run_gui(name: str, net: bool, port: int) -> int:
    m = MACHINES[name]
    rom = pick_rom(name, net)
    gui = ROOT / "build" / "neost"
    if not gui.is_file():
        sys.exit(f"{gui} missing: cmake --build build --target neost")
    with tempfile.TemporaryDirectory(prefix="neost-linux-") as tmp:
        cfgdir = Path(tmp) / "neost"
        cfgdir.mkdir()
        cfg = {"rom": str(rom), "disk": "", "diskb": "", "midi_out_port": "0", **m["cfg"]}
        argv = [str(gui)]
        if net:
            argv += ["--nf-ethernet"]
            cfg.update({"gemdos": "", m["disk"]: str(make_disk(Path(tmp), debug=False)), "ethernec": "0",
                        "nat": "0", "nat_forwards": f"tcp:127.0.0.1:{port}:22"})
        else:
            cfg.update({"gemdos": str(HD), "gemdos_ro": "1"})
            argv += ["--auto", AUTO]
        (cfgdir / "neost.cfg").write_text("".join(f"{k}={v}\n" for k, v in cfg.items()))
        print(f"{name}: {m['label']}, {rom.name}; Linux boots in about a minute")
        if net:
            print(f"then: python3 tools/run_linux.py ssh --port {port} 'uname -a'   (root, empty password)")
        env = dict(os.environ, XDG_CONFIG_HOME=tmp)
        return subprocess.call(argv, cwd=ROOT, env=env)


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


def run_net(name: str, port: int, keep: Path | None, serve: bool) -> bool:
    """Headless, réseau : attend Dropbear, se connecte en SSH, lance uname (ou tourne : --serve)."""
    import time
    m = MACHINES[name]
    rom = pick_rom(name, net=True)
    headless = ROOT / "build" / "neost-headless"
    with tempfile.TemporaryDirectory(prefix="neost-linux-net-") as tmp:
        img = make_disk(Path(tmp), debug=True)
        log = Path(tmp) / "kernel.log"
        cmd = [str(headless), str(rom), *m["args"], f"--{m['disk']}", str(img), "--nf-ethernet",
               "--nat-forwards", f"tcp:127.0.0.1:{port}:22", "--printer", str(log), "--frames", "100000000"]
        proc = subprocess.Popen(cmd, cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            deadline = time.monotonic() + 900
            text = ""
            while time.monotonic() < deadline and proc.poll() is None:
                text = log.read_text(errors="replace") if log.exists() else ""
                if "dropbear listening" in text or "Kernel panic" in text:
                    break
                time.sleep(2)
            up = "dropbear listening" in text
            if not up:
                print(f"{name:10} FAIL  dropbear did not start" + (" (kernel panic)" if "Kernel panic" in text else ""))
                return False
            if serve:
                print(f"{name}: Linux is up. python3 tools/run_linux.py ssh --port {port} 'COMMAND'  (Ctrl-C stops)")
                proc.wait()
                return True
            r = run_ssh(port, "uname -a; sed -n 's/^Model:[[:space:]]*//p' /proc/hardware")
            ok = r.returncode == 0 and "Linux atari" in r.stdout
            lines = r.stdout.strip().splitlines()
            print(f"{name:10} {'PASS' if ok else 'FAIL'}  {rom.name}, ssh: "
                  f"{(lines[-1] if lines else r.stderr.strip()[:120])}")
            return ok
        except KeyboardInterrupt:
            return True
        finally:
            proc.terminate()
            proc.wait()
            if keep:
                keep.mkdir(parents=True, exist_ok=True)
                shutil.copy(log, keep / f"{name}-net.log") if log.exists() else None


def main() -> int:
    if len(sys.argv) > 1 and sys.argv[1] == "ssh":
        sp = argparse.ArgumentParser(prog="run_linux.py ssh", description="Run a command in the Atari over SSH.")
        sp.add_argument("--port", type=int, default=SSH_PORT)
        sp.add_argument("command", nargs="?", default="uname -a")
        sa = sp.parse_args(sys.argv[2:])
        r = run_ssh(sa.port, sa.command)
        sys.stdout.write(r.stdout)
        sys.stderr.write(r.stderr)
        return r.returncode

    ap = argparse.ArgumentParser(description="Boot Linux/m68k on NeoST (linux/hd).")
    ap.add_argument("machine", choices=[*MACHINES, "all"])
    ap.add_argument("--check", action="store_true", help="headless: verify /init and the framebuffer")
    ap.add_argument("--frames", type=int, help="headless frame budget (default per machine)")
    ap.add_argument("--keep", type=Path, help="with --check: copy kernel logs and screenshots here")
    ap.add_argument("--net", action="store_true",
                    help="boot from an IDE/SCSI disk with the NatFeat Ethernet and SSH (EmuTOS)")
    ap.add_argument("--serve", action="store_true", help="with --net: headless, run until Ctrl-C")
    ap.add_argument("--port", type=int, default=SSH_PORT, help="host port for SSH (127.0.0.1)")
    a = ap.parse_args()
    a.net = a.net or a.serve
    names = list(MACHINES) if a.machine == "all" else [a.machine]
    if not a.check and not a.serve:
        if len(names) > 1:
            ap.error("the GUI starts one machine: falcon030, falcon040 or tt")
        return run_gui(names[0], a.net, a.port)
    if a.net:
        if a.serve and len(names) > 1:
            ap.error("--serve starts one machine")
        return 0 if all([run_net(n, a.port, a.keep, a.serve) for n in names]) else 1
    results = [run_check(n, a.frames or MACHINES[n]["frames"], a.keep) for n in names]
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
