#!/usr/bin/env python3
"""Vérifie la CLI du profil Workstation et, avec --profile, amorce une copie de son disque depuis le bureau."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from compare_screenshot import _read_ppm
from workstation import ROOT, profile_size
GUI = ROOT / "build" / ("neost.exe" if os.name == "nt" else "neost")


def launch(gui, cwd, env, *args, timeout=30):
    return subprocess.run([str(gui), *map(str, args)], cwd=cwd, env=env, text=True,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=timeout)


def expect(result, code, message):
    if result.returncode != code or message not in result.stdout:
        raise ValueError(f"expected exit {code} and {message!r}, got {result.returncode}\n{result.stdout}")


def check_cli(gui, work, env):
    invalid = work / "invalid"
    invalid.mkdir()
    expect(launch(gui, work, env, "--help"), 0, "--workstation DIR")
    expect(launch(gui, work, env, "--workstation"), 2, "--workstation requires a directory")
    expect(launch(gui, work, env, "--workstation", invalid / "missing"), 2, "directory not found")
    expect(launch(gui, work, env, "--workstation", invalid), 2, "workstation.ini")
    expect(launch(gui, work, env, "--workstation", invalid, "--nova"), 2, "excludes")
    expect(launch(gui, work, env, "--workstation", invalid, "any.st"), 2, "excludes")
    expect(launch(gui, work, env, "--workstation", invalid, "--workstation", invalid), 2, "only be specified once")
    (invalid / "workstation.ini").write_text("[workstation]\nformat=99\n", encoding="ascii")
    (invalid / "etos512us.img").touch()
    (invalid / "workstation.img").touch()
    expect(launch(gui, work, env, "--workstation", invalid), 2, "unsupported workstation.ini")
    (invalid / "workstation.ini").write_text("[workstation]\nformat=1\n", encoding="ascii")
    expect(launch(gui, work, env, "--workstation", invalid), 2, "expected a 512 KiB US EmuTOS ROM")
    print("PASS: Workstation command-line validation")


def check_boot(gui, work, env, source, frames):
    expected_width, expected_height = profile_size(source)
    profile = work / "Workstation Test"
    profile.mkdir()
    for name in ("workstation.ini", "etos512us.img", "workstation.img"):
        shutil.copyfile(source / name, profile / name)
    # Les clés étrangères dans le manifeste ne peuvent monter de dossier ni activer
    # les périphériques hôtes. Le répertoire désigné n'existe pas.
    with (profile / "workstation.ini").open("a", encoding="ascii") as manifest:
        manifest.write("\nhostfs=/nonexistent/neost-workstation-check\n"
                       "hostfs_write=1\nnf_ethernet=1\nnf_clipboard=1\n")
    env["NEOST_GEMDOS_DIR"] = str(work / "foreign-gemdos")
    env["NEOST_ACSI_IMG"] = str(work / "foreign-acsi.img")
    capture = work / "desktop.ppm"
    boot = launch(gui, work, env, "--workstation", profile, "--run-frames", frames,
                  "--shot", capture, timeout=300)
    expect(boot, 0, "[workstation] Falcon 68040 at 32 MHz, 14 MiB ST-RAM, 64 MiB fast RAM, fVDI")
    if "CPU halted" in boot.stdout or "foreign-gemdos" in boot.stdout or "foreign-acsi.img" in boot.stdout:
        raise ValueError(f"Workstation boot loaded a foreign disk or halted\n{boot.stdout}")
    width, height, rgb = _read_ppm(capture)
    if (width, height) != (expected_width, expected_height) or not any(rgb):
        raise ValueError(f"expected a visible fVDI desktop at {expected_width}x{expected_height}, "
                         f"got {width}x{height}\n{boot.stdout}")
    print(f"PASS: Workstation GUI boot and fVDI desktop {width}x{height}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gui", type=Path, default=GUI)
    parser.add_argument("--profile", type=Path, help="directory containing the generated Workstation")
    parser.add_argument("--frames", type=int, default=4500)
    args = parser.parse_args()
    try:
        with tempfile.TemporaryDirectory(prefix="neost-workstation-gui-") as directory:
            work = Path(directory)
            # Une configuration hostile au résultat attendu, avec un emplacement privé.
            config = work / "neost" / "neost.cfg"
            config.parent.mkdir()
            marker = b"machine=st\nmem=1m\nide=/nonexistent/neost-workstation-foreign.img\n"
            config.write_bytes(marker)
            env = dict(os.environ, XDG_CONFIG_HOME=directory, APPDATA=directory, TMPDIR=directory)
            check_cli(args.gui.resolve(), work, env)
            if args.profile:
                check_boot(args.gui.resolve(), work, env, args.profile.resolve(), args.frames)
            if config.read_bytes() != marker:
                raise ValueError("the regular configuration changed")
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
