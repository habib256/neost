#!/usr/bin/env python3
"""Teste le démarrage des cartouches de mesure TT, sans ROM Atari."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from make_tt_ram_probe import cartridge as ram_cartridge, decode
from make_tt_timing_probe import CASES, cartridge as timing_cartridge

ROOT = Path(__file__).resolve().parents[1]
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")


def write_boot_rom(path):
    # En-tête accepté par le chargeur TT, fabriqué comme dans selftest_logic.
    # Le seul code exécuté initialise la pile puis saute à la cartouche.
    image = bytearray(512 * 1024)
    struct.pack_into(">HHII", image, 0, 0x602E, 0x0306, 0xE00030, 0xE00000)
    struct.pack_into(">HIHI", image, 0x30, 0x2E7C, 0x4000, 0x4EF9, 0xFA0004)
    path.write_bytes(image)


def check(directory):
    rom, cart, capture = (directory / n for n in ("boot.img", "cart.bin", "bytes"))
    write_boot_rom(rom)
    disk = directory / "target.raw"
    original_disk = bytes(16 * 512)
    disk.write_bytes(original_disk)

    def run(code, mem, *args):
        cart.write_bytes(code)
        capture.unlink(missing_ok=True)
        result = subprocess.run([HEADLESS, rom, "--machine", "tt", "--mem", mem, "--cart", cart,
                                 "--no-disk", "--frames", "40", *args], capture_output=True,
                                text=True, timeout=30)
        if result.returncode or "CPU halted" in result.stderr:
            raise ValueError(result.stderr)
        return capture.read_bytes()

    for mem in ("2m", "4m", "10m"):
        raw = run(ram_cartridge(), mem, "--printer", capture)
        # Valider le format, les statuts et les trois phases. Les valeurs lues
        # sont précisément celles que la mesure sur carte doit départager.
        decode(raw)
        print(f"PASS: {mem} ST-RAM probe, {len(raw)} Centronics bytes")
    if sys.platform != "win32":
        import resource
        import signal

        def one_byte_limit():
            signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
            resource.setrlimit(resource.RLIMIT_FSIZE, (1, 1))

        # La même cartouche émet 241 octets. Le fichier accepte le premier
        # puis renvoie EFBIG. L'échec doit parvenir au pilote dans les deux modes.
        for mode, commands in ((["--frames", "40"], None), (["--server"], "run 40\nquit\n")):
            capture.unlink(missing_ok=True)
            result = subprocess.run([HEADLESS, rom, "--machine", "tt", "--mem", "2m", "--cart", cart,
                                     "--no-disk", "--printer", capture, *mode], input=commands,
                                    capture_output=True, text=True, timeout=30, preexec_fn=one_byte_limit)
            if (result.returncode != 1 or capture.stat().st_size != 1
                    or f"FAILED printer capture {capture}" not in result.stderr):
                raise ValueError(f"{mode}: truncated printer capture, exit {result.returncode}\n{result.stderr}")
            print(f"PASS: {mode[0]} reports the truncated Centronics capture")
    for case in CASES:
        options = []
        if case == "ecl":
            options = ["--mono"]
        elif case == "dma":
            options = ["--scsi", disk]
        raw = run(timing_cartridge(case), "4m", "--dump-at", "39", "1000", "6", capture, *options)
        expected = bytes.fromhex("000354540000" if case == "iack" else "000054540000")
        if raw != expected:
            raise ValueError(f"{case}: diagnostic marker {raw.hex()}, expected {expected.hex()}")
        print(f"PASS: {case} probe")
    if disk.read_bytes() != original_disk:
        raise ValueError("SCSI INQUIRY probe modified its target")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="neost-tt-probes-") as folder:
        try:
            check(Path(folder))
        except (OSError, ValueError, subprocess.SubprocessError) as exc:
            sys.exit(f"TT probes FAIL: {exc}")
