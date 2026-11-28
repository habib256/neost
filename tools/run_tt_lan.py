#!/usr/bin/env python3
"""Échange de deux trames SDLC par deux TT invités et le transport headless normal."""
import argparse
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time

from timing_extended import Assembler

ROOT = Path(__file__).resolve().parent.parent
CONTROL, DATA, MARKER = 0x8C81, 0x8C83, 0x1000


def program(initiator):
    a = Assembler()

    def write(reg, value):
        a.byte(CONTROL, reg)
        a.byte(CONTROL, value)

    def wait(bit, tag):
        a.label(tag)
        a.w(0x0838, bit, CONTROL)  # BTST #bit,RR0
        a.branch(0x6700, tag)

    def transmit(payload):
        a.byte(CONTROL, 0x80)  # Reset TX CRC
        a.byte(CONTROL, 0xC0)  # Reset TX EOM
        for i, byte in enumerate(payload):
            wait(2, f"tx{i}")
            a.byte(DATA, byte)
        wait(6, "tx_eom")

    def receive(payload):
        for i, byte in enumerate(payload):
            wait(0, f"rx{i}")
            a.w(0x0C38, byte, DATA)  # CMPI.B #octet,RR8
            a.branch(0x6600, "fail")
        wait(0, "fcs_low")
        a.w(0x1038, DATA)  # premier octet du FCS
        wait(0, "fcs_high")
        a.byte(CONTROL, 1)
        a.w(0x0C38, 0x87, CONTROL)  # EOF, CRC correct et résidu d'un octet entier
        a.branch(0x6600, "fail")
        a.w(0x1038, DATA)

    a.w(0x46FC, 0x2700)
    for reg, value in [(15, 0), (4, 0x20), (7, 0x7E), (3, 0xD1), (5, 0x69),
                       (10, 0x80), (11, 0x78), (14, 0xC0), (14, 0xA0), (14, 0x20)]:
        write(reg, value)
    a.address(MARKER, 0x52445921)  # « RDY! » publié avant d'armer l'autre instance
    request = (0x42, 0x41, 0x01)
    reply = (0x41, 0x42, 0x02)
    if initiator:
        transmit(request)
        receive(reply)
    else:
        receive(request)
        transmit(reply)
    a.label("success"); a.w(0x4E72, 0x2700)
    a.label("fail"); a.w(0x4E72, 0x2700); a.branch(0x6000, "fail")
    return a.finish()


def ports():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as a, socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as b:
        for sock in (a, b):
            sock.bind(("127.0.0.1", 0))
        return a.getsockname()[1], b.getsockname()[1]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--binary", type=Path, default=ROOT / "build" /
                   ("neost-headless.exe" if sys.platform == "win32" else "neost-headless"))
    p.add_argument("--rom", type=Path, default=ROOT / "roms/tos306uk.img")
    args = p.parse_args()
    if not args.rom.is_file():
        print(f"TT LAN SKIP: {args.rom} missing")
        return 77
    help_text = subprocess.run([args.binary.resolve(), "--help"], capture_output=True, text=True).stdout
    if "--tt-lan" not in help_text:
        print("TT LAN SKIP: networking is disabled in this binary")
        return 77
    local, peer = ports()
    with tempfile.TemporaryDirectory(prefix="neost-tt-lan-") as tmp:
        folder = Path(tmp)
        base = [args.binary.resolve(), args.rom.resolve(), "--machine", "tt", "--mem", "2m",
                "--no-disk", "--frames", "3000"]
        processes, outputs = [], []
        try:
            for sender, name, src, dst in [(False, "listener", peer, local), (True, "sender", local, peer)]:
                cart, log = folder / f"{name}.bin", folder / f"{name}.log"
                data, labels = program(sender)
                cart.write_bytes(data)
                command = [*base, "--cart", cart, "--tt-lan", str(src), str(dst),
                           "--until-pc", f"{labels['success']:x}"]
                if not sender:
                    command += ["--probe", f"ready={MARKER:x}:4", "--probe-every", "1"]
                with log.open("wb") as out:
                    proc = subprocess.Popen(command, stdout=out, stderr=subprocess.STDOUT)
                processes.append(proc)
                outputs.append((log, labels["success"]))
                if not sender:
                    deadline = time.monotonic() + 15
                    while "52445921" not in log.read_text(errors="replace"):
                        if proc.poll() is not None or time.monotonic() >= deadline:
                            raise RuntimeError("listener did not reach SCC initialization")
                        time.sleep(0.01)
            for proc, (log, pc) in zip(processes, outputs):
                result = proc.wait(timeout=45)
                if result != 0 or f"pc=${pc:06x} reached" not in log.read_text(errors="replace").lower():
                    raise RuntimeError(f"guest did not finish at {pc:06x}")
        except (RuntimeError, subprocess.TimeoutExpired) as err:
            for log, _ in outputs:
                print(log.read_text(errors="replace")[-4000:], file=sys.stderr)
            raise SystemExit(f"TT LAN FAIL: {err}") from err
        finally:
            for proc in processes:
                if proc.poll() is None:
                    proc.terminate()
                    proc.wait(timeout=5)
    print("TT LAN PASS: two 68030 guests exchanged addressed SDLC frames with valid CRC")
    return 0


if __name__ == "__main__":
    sys.exit(main())
