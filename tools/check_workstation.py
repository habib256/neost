#!/usr/bin/env python3
"""Teste une copie du poste de travail avec un partage et un presse-papiers privés."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from compare_screenshot import _read_ppm
from run_os_judges import MINT_DESKTOP_WATCH, MTOOLS_ENV, mget
from workstation import ROOT, VERSION, ROM, default_profile, profile_size
from workstation_wallpaper import relative_path

# Ce test n’est jamais installé sur le disque utilisateur.
PROBE = """exec > /c/wscheck.txt 2>&1
cat /host/clipbrd/scrap.txt
echo WORKSTATION_OUT > /host/clipbrd/scrap.txt
cat /host/clipbrd/scrap.txt
cat '/p/hello world.txt'
echo GUEST_WRITE > '/p/guest write.txt'
ping -c 3 10.0.2.2 && echo PONG
echo END
""" + MINT_DESKTOP_WATCH


def verify(args, work):
    width, height = profile_size(args.profile)
    image = work / "test.img"
    shutil.copyfile(args.profile / "workstation.img", image)
    share = work / "share"
    share.mkdir()
    (share / "hello world.txt").write_bytes(b"HOST_READ\n")
    guest = work / "wsboot.sh"
    script = mget(str(image), "wsboot.sh")
    if not script:
        raise ValueError("Missing Workstation boot script")
    guest.write_bytes(script + b"\n" + PROBE.encode("ascii"))
    subprocess.run(["mcopy", "-o", "-i", f"{image}@@1024", guest, "::wsboot.sh"],
                   env=MTOOLS_ENV, check=True)
    capture = work / "desktop.ppm"
    boot = subprocess.run([args.headless.resolve(), (args.profile / ROM).resolve(),
                           "--no-disk", "--machine", "falcon", "--falcon-cpu", "68040",
                           "--falcon-cpu-mhz", "32", "--mem", "14m", "--tt-ram", "64m",
                           "--ide", image, "--fvdi", "--nf-ethernet", "--nf-clipboard-text",
                           "WORKSTATION_IN\n", "--hostfs", share, "--hostfs-write",
                           "--frames", "3800", "--screenshot", capture],
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT, cwd=work, timeout=540)
    if boot.returncode or b"CPU halted" in boot.stdout:
        raise ValueError(boot.stdout[-1800:].decode(errors="replace"))

    def read(name):
        return (mget(str(image), name) or b"").replace(b"\r", b"")

    xa = read(f"mint/{VERSION}/xaaes/xa_boot.log")
    results = read("wscheck.txt")
    w, h, pix = _read_ppm(capture)
    wallpaper = Path("mint") / VERSION / relative_path(width, height)
    background = mget(str(image), wallpaper.as_posix()) or b""
    # Vérifier les couleurs du fichier MFDB jusqu'à la dernière ligne utile.
    offsets = [y * width + x for y in (height // 12, 2 * height // 3, height - 1)
               for x in (width // 5, 2 * width // 3, 9 * width // 10)]
    dimensions = f"size=[{width},{height}]".encode("ascii")
    checks = {
        f"{width}x{height}x32": (w, h) == (width, height) and
                               dimensions in xa and b"bitplanes=32" in xa,
        "XaAES and TeraDesk": b"Launch shell" in xa and read("desktop.txt").startswith(b"/proc/desktop."),
        "wallpaper": len(background) == width * height * 4 and
                     all(pix[i*3:i*3+3] == background[i*4+1:i*4+4] for i in offsets),
        "clipboard": b"WORKSTATION_IN\nWORKSTATION_OUT\n" in results and
                     b"u:\\host\\clipbrd" in read("wsclip.cnf") and b"wsclip.cnf" in xa,
        "HostFS": b"HOST_READ" in results and (share / "guest write.txt").is_file() and
                  (share / "guest write.txt").read_bytes().strip() == b"GUEST_WRITE",
        "Ethernet": b"3 packets transmitted, 3 packets received" in results and b"PONG\nEND" in results,
    }
    if args.screenshot:
        shutil.copyfile(capture, args.screenshot)
    for name, result in checks.items():
        print("PASS" if result else "FAIL", name)
    if not all(checks.values()):
        raise ValueError(f"{results!r}\n{xa[-1600:]!r}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", type=Path, default=default_profile("ocean"))
    parser.add_argument("--headless", type=Path, default=ROOT / "build" /
                        ("neost-headless.exe" if os.name == "nt" else "neost-headless"))
    parser.add_argument("--screenshot", type=Path)
    try:
        with tempfile.TemporaryDirectory(prefix="neost-workstation-test-") as directory:
            verify(parser.parse_args(), Path(directory))
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
