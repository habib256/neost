#!/usr/bin/env python3
"""Installer, vérifier et lancer un bureau personnel FreeMiNT sous NeoST."""

import argparse
from configparser import ConfigParser, Error as ConfigError
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

import workstation_style
import workstation_wallpaper

ROOT = Path(__file__).resolve().parents[1]
PROFILES = {"ocean": ("Ocean", 1440, 900), "graphite": ("Graphite", 1920, 1080)}
WEB_WIDTH, WEB_HEIGHT = 800, 600
ROM = "etos512us.img"
DRIVER_HASH = "01a7dad00912b675c58fc2778f18a5d86d6e35b4949154b8224516d311930b6d"
VERSION = "1-19-816"
BOOT = r"""# NeoST Workstation
if test -d /host/clipbrd; then
    echo 'clipboard = u:\host\clipbrd\' > /c/wsclip.cnf
else
    echo 'clipboard = c:\clipbrd\' > /c/wsclip.cnf
fi
ifconfig eth0 addr 10.0.2.15 netmask 255.255.255.0 up >/dev/null 2>&1 &&
    route add default eth0 gw 10.0.2.2 >/dev/null 2>&1
true
"""


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def default_profile(theme):
    return ROOT / "workstations" / PROFILES[theme][0]


def profile_size(profile):
    manifest = ConfigParser(interpolation=None)
    try:
        with (profile / "workstation.ini").open(encoding="ascii") as source:
            manifest.read_file(source)
    except ConfigError as error:
        raise ValueError(f"{profile}: invalid workstation.ini") from error
    theme = manifest.get("workstation", "theme", fallback="")
    if theme not in PROFILES:
        raise ValueError(f"{profile}: unknown Workstation theme {theme!r}")
    _, width, height = PROFILES[theme]
    if manifest.get("workstation", "resolution", fallback="") != f"{width}x{height}":
        raise ValueError(f"{profile}: expected {width}x{height} for {theme}")
    return width, height


def full_height(driver):
    # fVDI 57454496, fvdi/drivers/aranym/spec.c:387. Dans cette seule copie
    # destinée à XaAES, conserver les 8 lignes que le masque retire pour EmuDesk.
    # Les deux copies compilées de la fonction ont la même séquence 68020.
    if hashlib.sha256(driver).hexdigest() != DRIVER_HASH:
        raise ValueError("Unexpected fVDI ARAnyM driver")
    original = bytes.fromhex("0242 fff0 5342 3542 0048")
    if driver.count(original) != 2:
        raise ValueError("Unexpected fVDI desktop coordinate calculation")
    return driver.replace(original, bytes.fromhex("0242 ffff 5342 3542 0048"))


# Paquets de bureau : les binaires de FreeMiNT construits depuis son dépôt, XaAES,
# TeraDesk et fVDI, dont les sources épinglées accompagnent la version publiée.
# bash, coreutils, ping, e2fsprogs et dosfstools viennent d'autres projets
# (.scripts/bash/bash.txt et util.sh:426-447 de FreeMiNT 816d5f70) : leurs sources
# exactes ne sont pas épinglées, ils restent hors du disque de départ.
PACKAGE_EXCLUDED_BIN = {"bash", "cat", "cp", "dd", "env", "ln", "ls", "md5sum", "mkdir", "mv", "rm",
                        "ping", "e2fsck", "mke2fs", "tune2fs", "fsck.fat", "fatlabel", "mkfs.fat",
                        "fscheck.sh"}
PACKAGE_BOOT = (b"exec u:/bin/ifconfig eth0 addr 10.0.2.15 netmask 255.255.255.0 up\r\n"
                b"exec u:/bin/route add default eth0 gw 10.0.2.2\r\n")
TERADESK_SHA = "92bf88103fb8665212308de1880f3bec499e3cac3636a49a882935993cd365f0"


def package_component(member):
    root = f"mint/{VERSION}/sys-root/"
    if member.startswith(root + "bin/"):
        return member[len(root + "bin/"):] not in PACKAGE_EXCLUDED_BIN
    desk = root + "opt/GEM/teradesk/"
    if member.startswith(root + "opt/GEM/"):
        return member.startswith(desk) and member[len(desk):].upper() not in {"DESKTOS.PRG", "DESK_CF.PRG"}
    return True


def web_component(member):
    # Le disque public ne distribue que le noyau, XaAES et TeraDesk.
    system = f"mint/{VERSION}/"
    desk = system + "sys-root/opt/GEM/teradesk/"
    return (member == "auto/mint-816.prg"
            or member in {system + "mintara.prg", system + "mint.cnf"}
            or member.startswith(system + "xaaes/")
            or (member.startswith(desk) and member[len(desk):].upper() not in {"DESKTOS.PRG", "DESK_CF.PRG"}))


def configure(tree, mint, fvdi, theme, width, height, *, web=False, package=False):
    # Les deux archives sont épinglées et contrôlées AVANT extraction par acquire.
    system = tree / "mint" / VERSION
    with zipfile.ZipFile(mint) as package:
        for member in package.namelist():
            if not member.startswith(("mint/", "auto/")):
                continue
            if web and not web_component(member):
                continue
            if package and not package_component(member):
                continue
            if member.startswith(f"mint/{VERSION}/sys-root/opt/GEM/"):
                app = member.split("/")[5]
                if app not in ("", "teradesk", "toswin2", "qed"):
                    continue
            package.extract(member, tree)
    # Le chargeur Falcon cherche mint040.prg. mintara.prg est la variante 040
    # compilée avec les Native Features, nécessaire pour HostFS et les XIF/XFS.
    kernel = (system / "mintara.prg").read_bytes()
    for path in system.glob("mint*.prg"):
        path.unlink()
    (system / "mint040.prg").write_bytes(kernel)
    (tree / "clipbrd").mkdir()
    cnf = system / "mint.cnf"
    data = cnf.read_bytes()
    if web:
        readme = (ROOT / "packaging/web/ocean-readme.txt").read_text(encoding="ascii")
        (tree / "README.TXT").write_bytes(readme.replace("\n", "\r\n").encode("ascii"))
        check_teradesk(system)
        # Cette image ne lance ni shell ni pilotes supplémentaires.
        data = b"".join(line for line in data.splitlines(keepends=True)
                        if not line.startswith((b"exec ", b"sln ", b"setenv SHELL")))
        gem = b"GEM=${SYSDIR}xaaes/xaloader.prg"
        data = data.replace(gem, b"sln ${SYSDIR}sys-root/opt u:/opt\r\n" + gem)
        cnf.write_bytes(data)
    else:
        for name in ("nfeth.xif", "aranym.xfs"):
            shutil.copyfile(system / "aranym" / name, system / name)
        (system / "sys-root/etc/resolv.conf").write_bytes(b"nameserver 10.0.2.3\n")
        gem = b"GEM=${SYSDIR}xaaes/xaloader.prg"
        if data.count(gem) != 1:
            raise ValueError("Missing FreeMiNT AES launch entry")
        if package:
            # Sans shell : le réseau se règle par mint.cnf, le presse-papiers est celui de l'hôte
            # (le sélecteur l'active par défaut ; décoché, XaAES n'a plus de presse-papiers).
            check_teradesk(system)
            readme = (ROOT / "packaging/workstation/README.TXT").read_text(encoding="ascii")
            (tree / "README.TXT").write_bytes(readme.replace("\n", "\r\n").encode("ascii"))
            (tree / "wsclip.cnf").write_bytes(b"clipboard = u:\\host\\clipbrd\\\r\n")
            data = b"".join(line for line in data.splitlines(keepends=True)
                            if not line.startswith(b"setenv SHELL"))
            cnf.write_bytes(data.replace(gem, PACKAGE_BOOT + gem))
        else:
            (tree / "wsboot.sh").write_bytes(BOOT.encode("ascii"))
            cnf.write_bytes(data.replace(gem, b"exec u:/bin/bash u:/c/wsboot.sh\r\n" + gem))
    with zipfile.ZipFile(fvdi) as package:
        (tree / "auto/fvdi.prg").write_bytes(package.read("fvdi/auto/fvdi.prg"))
        (tree / "gemsys").mkdir()
        driver = full_height(package.read("fvdi/gemsys/aranym.sys"))
        (tree / "gemsys/aranym.sys").write_bytes(driver)
        config = package.read("fvdi/fvdiara.sys")
        mode = f"{width}x{height}x32".encode("ascii")
        # Garder les étiquettes de saut uniques, même si un autre choix annonce le même mode.
        driver_mode = b"01r aranym.sys mode 1024x768x32@"
        if config.count(driver_mode) != 1:
            raise ValueError("Unexpected fVDI default mode")
        config = config.replace(driver_mode, b"01r aranym.sys mode " + mode + b"@")
        config = config.replace(b'echo "1 - 1024x768x32"', b'echo "1 - ' + mode + b'"')
        (tree / "fvdi.sys").write_bytes(config)
    workstation_style.apply(tree, system, width, height, theme)
    xa = system / "xaaes/xaaes.cnf"
    if web or package:
        # TOSWIN2 n'est pas sur ces disques : pas de lancement automatique (ni TOSRUN, en paquet).
        dropped = (b"run ", b"setenv TOSRUN") if package else (b"run ",)
        xa.write_bytes(b"".join(line for line in xa.read_bytes().splitlines(keepends=True)
                                if not line.startswith(dropped)))
    if not web:
        with xa.open("ab") as out:
            out.write(b"\r\ninclude c:\\wsclip.cnf\r\n")
    workstation_wallpaper.write(system, width, height, theme)


def check_teradesk(system):
    if sha(system / "sys-root/opt/GEM/teradesk/DESKTOP.PRG") != TERADESK_SHA:
        raise ValueError("Unexpected TeraDesk executable (expected upstream 8035b6e1)")


def install(args, *, web=False, package=False):
    from workstation_media import acquire
    destination = args.profile
    _, width, height = PROFILES[args.theme]
    if web:
        width, height = WEB_WIDTH, WEB_HEIGHT
    if destination.exists() or destination.is_symlink():
        raise ValueError(f"{destination} already exists. Choose a new --profile directory.")
    for tool in ("mcopy", "mmd", "mdir", "mformat"):
        if not shutil.which(tool):
            raise ValueError(f"Missing {tool}. Install mtools first.")
    rom = ROOT / "roms" / ROM
    if sha(rom) != "167f5f148419a684a3646519ef12cd7be00e1a35e10040358184f4d471e27da9":
        raise ValueError("Expected EmuTOS 1.4 US 512 KiB")
    mint, fvdi = acquire(args.cache, args.mint, args.fvdi, args.offline)
    destination.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=destination.parent, prefix=".neost-") as tmp:
        tree, profile = Path(tmp) / "tree", Path(tmp) / "profile"
        profile.mkdir()
        configure(tree, mint, fvdi, args.theme, width, height, web=web, package=package)
        # make_hd_image trie AUTO. FVDI.PRG passe avant MINT-816.PRG.
        subprocess.run([sys.executable, ROOT / "tools/make_hd_image.py", tree,
                        profile / "workstation.img", "--size-mb", "31", "--no-driver",
                        "--label", "NEOST"], check=True)
        shutil.copyfile(rom, profile / ROM)
        (profile / "Shared").mkdir()
        (profile / "workstation.ini").write_text(
            f"[workstation]\nformat=1\ntheme={args.theme}\nresolution={width}x{height}\n"
            f"mint_sha256={sha(mint)}\nfvdi_sha256={sha(fvdi)}\nrom_sha256={sha(rom)}\n",
            encoding="ascii")
        (profile / "README.txt").write_text(
            "NeoST Workstation | FreeMiNT + XaAES + TeraDesk\n"
            "Start with neost --workstation <this directory>. Keep a backup of workstation.img.\n"
            "Host access is off by default. See docs/WORKSTATION.md for session options.\n"
            f"Local fVDI 57454496 modification: expose all {height} lines in aranym.sys.\n"
            "Source and license information: docs/WORKSTATION.md.\n", encoding="ascii")
        profile.rename(destination)
    print(f"Installed NeoST Workstation in {destination}")


def run(args):
    profile = args.profile
    if args.write and args.share is None:
        raise ValueError("--write requires --share [DIR]")
    cmd = [args.gui.resolve(), "--workstation", profile]
    if args.ethernet:
        cmd.append("--nf-ethernet")
    if args.clipboard:
        cmd.append("--nf-clipboard")
    if args.share is not None:
        shared = profile / "Shared" if args.share == "" else Path(args.share).expanduser().resolve()
        if not shared.is_dir():
            raise ValueError(f"Not a shared directory: {shared}")
        cmd.extend(["--hostfs", shared])
        if args.write:
            cmd.append("--hostfs-write")
    return subprocess.run(cmd, cwd=ROOT).returncode


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    create = commands.add_parser("install", help="create a new personal disk")
    create.add_argument("--cache", type=Path, default=ROOT / "build/os-media")
    create.add_argument("--offline", action="store_true")
    create.add_argument("--mint", type=Path)
    create.add_argument("--fvdi", type=Path)
    launch = commands.add_parser("run", help="boot this profile")
    launch.add_argument("--gui", type=Path, default=ROOT / "build" / ("neost.exe" if os.name == "nt" else "neost"))
    launch.add_argument("--ethernet", action="store_true")
    launch.add_argument("--clipboard", action="store_true")
    launch.add_argument("--share", nargs="?", const="", metavar="DIR", help="mount DIR or Shared on P: (read-only)")
    launch.add_argument("--write", action="store_true", help="enable writes to the selected share")
    for action in (create, launch):
        action.add_argument("--theme", choices=PROFILES, default="ocean",
                            help="profile theme (default: ocean)")
        action.add_argument("--profile", type=Path,
                            help="profile directory (defaults to workstations/Ocean or workstations/Graphite)")
    args = parser.parse_args()
    args.profile = (args.profile or default_profile(args.theme)).expanduser().absolute()
    try:
        if args.command == "install":
            install(args)
            return 0
        return run(args)
    except (OSError, ValueError, RuntimeError, zipfile.BadZipFile, KeyError, subprocess.SubprocessError) as error:
        print(f"Workstation: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
