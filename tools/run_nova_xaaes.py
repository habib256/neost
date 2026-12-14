#!/usr/bin/env python3
"""Amorce FreeMiNT et XaAES sur TT avec les pilotes Joebar NOVA ou fVDI."""

import argparse
import hashlib
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

from compare_screenshot import _read_ppm
from run_nova import AUTO, CASES, HEADLESS, HICOLOR, HICOLOR_MODES, ROOT
from run_os_judges import MINT_DESKTOP_WATCH, MTOOLS_ENV, PINS, make_image, mget, mint_tree

MINT_ZIP = "freemint-1-19-428c9f2f-tt_falcon_clones.zip"
VERSION = "1-19-428"
TERADESK = rb"Launch shell 'u:\opt\GEM\teradesk\desktop.prg'"


# Largeur, hauteur, nombre de plans publié par XaAES et empreinte du pilote.
MODES = {
    "T0": (1024, 768, 4, CASES["tt"][2]),
    # XaAES expose les deux codages en mots de 16 bits. Le banc GEM distingue les masques en VRAM.
    "rgb555": (640, 480, 16, HICOLOR["tt", "T4"][1]),
    "rgb565": (640, 480, 16, HICOLOR["tt", "T4"][1]),
    "fvdi": (1024, 768, 32, "673620b17940ebd6d0d569d83ba17cfd06f86cea59a9db16eed6de0583bb5058"),
}


def prepare_disk(work, mint, driver, mode):
    tree = Path(mint_tree(str(mint), str(work), VERSION, False))
    with (tree / "test.sh").open("a", encoding="ascii") as script:
        script.write(MINT_DESKTOP_WATCH)
    auto = work / "boot"
    auto.mkdir()
    with zipfile.ZipFile(driver) as archive:
        if mode == "fvdi":
            (tree / "GEMSYS").mkdir()
            (tree / "GEMSYS/ARANYM.SYS").write_bytes(archive.read("fvdi/gemsys/aranym.sys"))
            (tree / "FVDI.SYS").write_bytes(archive.read("fvdi/fvdiara.sys"))
            (auto / "FVDI.PRG").write_bytes(archive.read("fvdi/auto/fvdi.prg"))
            names = ("FVDI.PRG",)
        else:
            names = AUTO
            variant = "T0" if mode == "T0" else "T4"
            for name in names:
                data = archive.read(f"{variant}/AUTO/{name}")
                if name == "MENU.INF" and variant == "T4":
                    data = HICOLOR_MODES["tt", mode][1].to_bytes(2, "big") + data[2:]
                (auto / name).write_bytes(data)
    mint_auto = auto / "MINT-428.PRG"
    (tree / "auto" / "mint-428.prg").rename(mint_auto)
    image = work / "mint.img"
    make_image(str(tree), str(image), 24)
    # L'ordre FAT d'insertion place le pilote vidéo et la VDI devant le noyau.
    subprocess.run(["mcopy", "-i", f"{image}@@1024", *[str(auto / name) for name in names],
                    str(mint_auto), "::/AUTO/"], env=MTOOLS_ENV, capture_output=True, check=True)
    return image


def run(args, work):
    image = prepare_disk(work, args.mint, args.driver, args.mode)
    w, h, depth, _ = MODES[args.mode]
    capture = work / "desktop.ppm"
    boot = subprocess.run(
        [str(args.headless.resolve()), str(ROOT / "roms" / "etos512us.img"),
         "--machine", "tt", "--mem", "4m", "--tt-ram", "32m", "--fvdi" if args.mode == "fvdi" else "--nova",
         "--no-disk", "--scsi", str(image), "--frames", str(args.frames), "--walk-mouse",
         "--screenshot", str(capture)],
        cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=420,
    )
    (work / "boot.log").write_bytes(boot.stdout)
    if boot.returncode or b"CPU halted" in boot.stdout:
        raise ValueError(f"NeoST returned {boot.returncode}\n{boot.stdout[-2000:].decode(errors='replace')}")

    result = mget(str(image), "result.txt") or b""
    log = mget(str(image), f"mint/{VERSION}/xaaes/xa_boot.log") or b""
    process = mget(str(image), "desktop.txt") or b""
    (work / "result.txt").write_bytes(result)
    (work / "xa_boot.log").write_bytes(log)
    (work / "desktop.txt").write_bytes(process)
    width, height, rgb = _read_ppm(capture)
    menu = rgb[:width * 18 * 3]
    menu_ink = sum(r == g == b == 0 for r, g, b in zip(menu[::3], menu[1::3], menu[2::3]))
    # La profondeur seule ne détecte pas un RAMDAC resté en RGB555 devant des
    # données RGB565. Le fond passe alors de (0,255,0) à (8,255,0) et le gris bleuit.
    colors = set(zip(rgb[::3], rgb[1::3], rgb[2::3]))
    picture_colors = len(colors)
    grey_menu = sum(r == b and abs(r - g) <= 4 and 150 < r < 215
                    for r, g, b in zip(menu[::3], menu[1::3], menu[2::3]))
    checks = {
        "MiNT boot script ran": b"\nEND" in result,
        "XaAES selected TeraDesk": TERADESK.lower() in log.lower(),
        "TeraDesk process observed": re.fullmatch(rb"/proc/desktop\.[0-9]+", process.strip(), re.I),
        "display resolution": (width, height) == (w, h),
        "XaAES video mode": re.search(fr"size=\[{w},{h}\], colours=\d+, bitplanes={depth}\b".encode(), log),
        "desktop pixels": menu_ink >= 100 and picture_colors >= 3,
        "neutral menu and green background": grey_menu > width * 5 and (0, 255, 0) in colors,
    }
    failed = [name for name, ok in checks.items() if not ok]
    details = f"{width}x{height}, {picture_colors} colors, {menu_ink} dark menu pixels"
    if failed:
        raise ValueError(f"{'; '.join(failed)} ({details})\nXaAES: {log[-1200:].decode(errors='replace')}")
    print(f"PASS: TT {args.mode}, FreeMiNT, XaAES and TeraDesk ({details})")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("driver", type=Path, help="original Joebar T0/T4 TT or fVDI 020 ZIP")
    parser.add_argument("--mode", choices=MODES, default="T0")
    parser.add_argument("mint", type=Path, help=f"FreeMiNT snapshot {MINT_ZIP}")
    parser.add_argument("--headless", type=Path, default=HEADLESS)
    parser.add_argument("--frames", type=int, default=5500)
    parser.add_argument("--keep", type=Path, help="copy logs and screenshot to this directory")
    args = parser.parse_args()
    try:
        for path, digest in ((args.driver, MODES[args.mode][3]), (args.mint, PINS[MINT_ZIP])):
            if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
                raise ValueError(f"{path}: unexpected distribution SHA-256")
        with tempfile.TemporaryDirectory(prefix="neost-nova-xaaes-") as directory:
            work = Path(directory)
            try:
                run(args, work)
            finally:
                if args.keep:
                    args.keep.mkdir(parents=True, exist_ok=True)
                    for name in ("boot.log", "xa_boot.log", "desktop.ppm", "desktop.txt", "result.txt"):
                        if (work / name).exists():
                            shutil.copyfile(work / name, args.keep / name)
    except (OSError, ValueError, zipfile.BadZipFile, KeyError, subprocess.SubprocessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        if isinstance(error, subprocess.CalledProcessError) and error.stderr:
            print(error.stderr.decode(errors="replace"), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
