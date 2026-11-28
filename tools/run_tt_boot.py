#!/usr/bin/env python3
"""TOS 3.06 et EmuTOS sur TT, mémoire, bureau et disquette."""
import argparse
import hashlib
import os
import re
from pathlib import Path
import subprocess
import sys
import tempfile

from compare_screenshot import _read_ppm
from run_libretro import write_floppy, write_prg

ROOT = Path(__file__).resolve().parents[1]
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")

# [C] Menus UK et DE relevés dans les ROM sur le bureau, avec leurs langues
# et leurs tailles de police. Empreintes de non-régression des libellés.
UK = "86795f855ace7cf729513965aecd07aa09c662efe5acb7debf18918adb0e69a1"
DE = "f322512a6955ca88fc1190ce506c13ecce090ccaea467273af511d8da39a0e1c"
DESK = "f65becf0077a7c75a9272ec0fd6e231a2684dfb3e54e7624f5fa12fd9fbdc384"
# Les captures TT-low et TT-medium du guide correspondent aussi à Hatari 36a8acf0.
NATIVE = "3e55245593ae59db4336bbe1d376c1eb60264e40bbdd35140479541bddab45f9"


def check_menu(path, size, x, y, height, expected):
    w, h, pixels = _read_ppm(path)
    if (w, h) != size:
        raise ValueError(f"{path.name}: expected {size}, got {w}x{h}")
    digest = hashlib.sha256()
    for line in range(y, y + height):
        start = (line * w + x) * 3
        digest.update(pixels[start:start + 290 * 3])
    if digest.hexdigest() != expected:
        raise ValueError(f"{path.name}: GEM menu differs ({digest.hexdigest()})")


def check_replay(directory, rom):
    # Deux processus repartent du même bureau. Le second coupe le parcours
    # après deux trames et le reprend dans un troisième processus.
    cmd = [str(HEADLESS), str(rom), "--machine", "tt", "--mem", "4m", "--tt-ram", "4m", "--no-disk"]
    for start, frames, name, traced in (("gem", 3, "direct", True), ("gem", 2, "pause", False),
                                        ("pause", 1, "replay", True)):
        args = [*cmd, "--load-state", str(directory / f"{start}.state"), "--frames", str(frames),
                "--save-state", str(directory / f"{name}.state")]
        if traced:
            args += ["--trace", str(directory / f"{name}.trace"), "--trace-from", str(frames - 1),
                     "--irq", "--screenshot", str(directory / f"{name}.ppm")]
        result = subprocess.run(args, capture_output=True, text=True, timeout=60,
                                env={**os.environ, "NEOST_TRACE_CYC": "1"})
        if result.returncode:
            raise ValueError(result.stderr)
    for ext in ("state", "ppm", "trace"):
        direct = (directory / f"direct.{ext}").read_bytes()
        if direct != (directory / f"replay.{ext}").read_bytes():
            raise ValueError(f"TT GEM replay differs in {ext}")
        if ext == "trace" and b">>> IRQ" not in direct:
            raise ValueError("TT GEM replay contains no interrupt")



def check_host_program(directory, rom):
    # Le programme publie sa propre adresse (LEA d16(PC),A0) et un témoin
    # d'exécution en ST-RAM, puis quitte avec Pterm0.
    prg = directory / "CHECK.PRG"
    write_prg(prg, [0x41fa, 0, 0x23c8, 0x0001, 0x9800,
                    0x23fc, 0x4754, 0x5421, 0x0001, 0x9804, 0x4267, 0x4e41])
    with prg.open("r+b") as f:
        f.seek(25)
        f.write(bytes([7]))  # FASTLOAD, TTRAMLOAD et TTRAMMEM
    result = subprocess.run([str(HEADLESS), str(rom), "--machine", "tt", "--mem", "4m",
                             "--tt-ram", "4m", "--no-disk", "--gemdos", str(directory),
                             "--auto", prg.name, "--frames", "2000", "--scancode-at", "800", "39",
                             "--probe", "exec=19800:4", "--probe", "done=19804:4", "--probe-every", "2000"],
                            capture_output=True, text=True, timeout=180)
    log = result.stdout + result.stderr
    match = re.search(r"exec=0x([0-9a-fA-F]+) done=0x47545421", log)
    if result.returncode or not match or not 0x01000000 <= int(match[1], 16) < 0x01400000:
        raise ValueError(f"TT-RAM GEMDOS program did not execute\n{log}")


def check_emutos(rom):
    # EmuTOS 1.4 512K US : le dossier AUTO exerce fichier, FAT et exécution
    # depuis la disquette. Le programme publie un témoin en ST-RAM puis quitte.
    with tempfile.TemporaryDirectory(prefix="neost-tt-emutos-") as tmp:
        d = Path(tmp)
        prg = d / "PROBE.PRG"
        write_prg(prg, [0x23fc, 0x454d, 0x5554, 0x0001, 0x9800, 0x4267, 0x4e41])
        disk = d / "probe.st"
        write_floppy(disk, {"AUTO/PROBE.PRG": prg.read_bytes()})
        gem = d / "gem.ppm"
        result = subprocess.run([str(HEADLESS), str(rom.resolve()), "--machine", "tt",
                                 "--mem", "4m", "--tt-ram", "4m", "--disk", str(disk),
                                 "--disk-ro", "--frames", "3300", "--screenshot", str(gem),
                                 "--dump-at", "3299", "19800", "4", str(d / "probe.bin")],
                                capture_output=True, text=True, timeout=360)
        log = result.stdout + result.stderr
        if result.returncode or "CPU halted" in log:
            raise ValueError(log)
        if (d / "probe.bin").read_bytes() != b"EMUT":
            raise ValueError(f"EmuTOS did not execute AUTO/PROBE.PRG from floppy\n{log}")
        check_menu(gem, (640, 480), 0, 2, 16, NATIVE)
    print("PASS: TT030 EmuTOS, floppy AUTO program and TT-medium GEM")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=("uk", "de", "medium", "low", "high", "hd", "emutos"))
    parser.add_argument("--rom", type=Path, help="EmuTOS 1.4 512K US ROM for the emutos case")
    args = parser.parse_args()
    case = args.case
    if case == "emutos":
        rom = args.rom or ROOT / "roms" / "etos512us.img"
        if not rom.is_file():
            print(f"SKIP: optional EmuTOS ROM missing ({rom})")
            return 77
        try:
            return check_emutos(rom)
        except (OSError, ValueError, subprocess.SubprocessError) as exc:
            print(f"FAIL: {exc}", file=sys.stderr)
            return 1
    if args.rom:
        parser.error("--rom applies to the emutos case")
    german = case == "de"
    rom = ROOT / "roms" / ("tos306de.img" if german else "tos306uk.img")
    if not rom.is_file():
        print(f"SKIP: optional Atari ROM missing ({rom.name})")
        return 77
    hd = case == "hd"
    native = case in ("medium", "low", "hd")
    mono = case == "high"
    st, fast = (2, 0) if german else (10, 16) if mono else (4, 4)
    with tempfile.TemporaryDirectory(prefix="neost-tt-") as tmp:
        d = Path(tmp)
        args = [str(HEADLESS), str(rom), "--machine", "tt", "--mem", f"{st}m",
                "--tt-ram", f"{fast}m" if fast else "0", "--scancode-at", "800", "39", "--key-hold", "5",
                "--frames", "3550", "--shot-every", "3300", str(d / "gem"), "--screenshot", str(d / "end.ppm"),
                "--probe", "phys=42e:4", "--probe", "top=5a4:4", "--probe", "valid=5a8:4", "--probe-every", "3300"]
        if mono:
            args += ["--mono"]
        if native:
            disk = d / "desktop.st"
            mode = "06" if case == "low" else "04"
            inf = (f"#E 18 {mode} 00 06 \r\n#M 00 00 00 FF A FLOPPY DISK@ @ \r\n"
                   "#M 01 00 00 FF B FLOPPY DISK@ @ \r\n#T 00 03 02 FF   TRASH@ @ \r\n")
            write_floppy(disk, {"NEWDESK.INF": inf.encode("ascii")}, high_density=hd)
            args += ["--disk", str(disk), "--disk-ro"]
        else:
            args += ["--no-disk"]
        if case == "uk":
            args += ["--mouse-at", "3300", "U" * 45 + "L" * 48 + "." * 8 + "R" * 4,
                     "--save-state", str(d / "gem.state")]
        env = {**os.environ, "NEOST_FDC_DEBUG": "1"} if hd else None
        result = subprocess.run(args, capture_output=True, text=True, timeout=360, env=env)
        log = result.stdout + result.stderr
        ramtop = (16 + fast) << 20 if fast else 0
        memory = f"phys=0x{st << 20:08x} top=0x{ramtop:08x}"
        if result.returncode or "CPU halted" in log or memory + " valid=0x1357bd13" not in log.lower():
            print(log, file=sys.stderr)
            return 1
        try:
            base = d / "gem03300.ppm"
            if native or mono:
                size = {"medium": (640, 480), "low": (320, 480), "high": (1280, 960), "hd": (640, 480)}[case]
                check_menu(base, size, 0, 2, 16, NATIVE)
            else:
                check_menu(base, (320, 200), 0, 0, 8, DE if german else UK)
            if hd:
                # Le premier fichier du FAT12 HD commence au secteur 33
                # (LBA zéro), soit piste 0, face 1, secteur 16 en CHS.
                if "[fdc-rd] tr=0 sr=16 side=1 off=16896 data=23452031" not in log:
                    raise ValueError("TT HD: TOS did not read NEWDESK.INF beyond sector 9")
            if case == "uk":
                check_menu(d / "end.ppm", (320, 200), 0, 0, 20, DESK)
                check_replay(d, rom)
                check_host_program(d, rom)
        except (OSError, ValueError, subprocess.SubprocessError) as exc:
            print(f"FAIL: {exc}", file=sys.stderr)
            return 1
    checks = "TOS RAM variables and GEM menus"
    if hd:
        checks += ", HD sector 16 read"
    print(f"PASS: TT030 {case}, {checks}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
