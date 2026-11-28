#!/usr/bin/env python3
"""Échange LLAP RTS/CTS puis données entre deux TT invités sur le port LAN."""
import argparse
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time

from timing_extended import Assembler
from run_tt_probes import write_boot_rom

ROOT = Path(__file__).resolve().parent.parent
CONTROL, DATA, MARKER = 0x8C81, 0x8C83, 0x1000


def program(initiator):
    a = Assembler()

    def write(reg, value):
        a.byte(CONTROL, reg)
        a.byte(CONTROL, value)

    def psg_bit(reg, mask, high):
        a.byte(0x8800, reg)
        a.w(0x1038, 0x8800)  # MOVE.B registre PSG,D0
        if high:
            a.w(0x0000, mask)         # ORI.B
        else:
            a.w(0x0200, 0xFF ^ mask)  # ANDI.B
        a.w(0x11C0, 0x8802)  # MOVE.B D0,PSG data

    def wait(bit, tag):
        a.label(tag)
        a.w(0x0838, bit, CONTROL)  # BTST #bit,RR0
        a.branch(0x6700, tag)

    def transmit(tag, payload):
        a.byte(CONTROL, 0x80)  # Reset TX CRC
        a.byte(CONTROL, 0xC0)  # Reset TX EOM
        for i, byte in enumerate(payload):
            wait(2, f"{tag}_tx{i}")
            a.byte(DATA, byte)
        wait(6, f"{tag}_eom")

    def receive(tag, payload):
        for i, byte in enumerate(payload):
            wait(0, f"{tag}_rx{i}")
            a.w(0x0C38, byte, DATA)  # CMPI.B #octet,RR8
            a.branch(0x6600, "fail")
        wait(0, f"{tag}_fcs_low")
        a.w(0x1038, DATA)  # premier octet du FCS
        wait(0, f"{tag}_fcs_high")
        a.byte(CONTROL, 1)
        a.w(0x0C38, 0x87, CONTROL)  # EOF, CRC correct et résidu d'un octet entier
        a.branch(0x6600, "fail")
        a.w(0x1038, DATA)

    a.w(0x46FC, 0x2700)
    # [B] Zilog UM010902-0609, pp. 165–171 : BRG depuis /RTxC divisé
    # par 2*(6+2) pour TX, DPLL FM depuis /RTxC divisé par 16 pour RX.
    for reg, value in [(15, 0), (4, 0x20), (7, 0x7E), (6, 0x41 if initiator else 0x42),
                       (3, 0xD5), (5, 0x69), (10, 0xE0), (11, 0x70), (12, 6), (13, 0),
                       (14, 0xC1), (14, 0xA1), (14, 0x21)]:
        write(reg, value)
    # PA7 du PSG commute le canal A entre Serial 2 et LAN. Préserver les
    # autres sorties (lecteurs, imprimante...) comme le ferait Offgibit.
    if initiator:
        psg_bit(7, 0x40, False)
        psg_bit(14, 0x80, False)  # le verrou bas ne pilote pas PA7 en entrée
        transmit("input", (0x42, 0x41, 0x82))
        psg_bit(14, 0x80, True)
    psg_bit(7, 0x40, True)
    if initiator:
        transmit("serial2", (0x42, 0x41, 0x81))  # ce paquet ne doit pas arriver sur le LAN
    psg_bit(14, 0x80, False)
    a.address(MARKER, 0x52445921)  # « RDY! » publié avant d'armer l'autre instance
    # [B] Apple, Inside AppleTalk, 2e éd., ch. 1 : adresses destination/source,
    # puis type. Le paquet de données porte un DDP court (longueur 7, deux octets utiles).
    request = (0x42, 0x41, 0x84)
    reply = (0x41, 0x42, 0x85)
    data = (0x42, 0x41, 0x01, 0, 7, 4, 4, 4, 0x01, 0x54)
    if initiator:
        transmit("rts", request)
        receive("cts", reply)
        transmit("data", data)
    else:
        receive("rts", request)
        transmit("cts", reply)
        receive("data", data)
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
    p.add_argument("--rom", type=Path, help="optional TT ROM in place of the generated cartridge launcher")
    args = p.parse_args()
    if args.rom is not None and not args.rom.is_file():
        print(f"TT LAN SKIP: {args.rom} missing")
        return 77
    help_text = subprocess.run([args.binary.resolve(), "--help"], capture_output=True, text=True).stdout
    if "--tt-lan" not in help_text:
        print("TT LAN SKIP: networking is disabled in this binary")
        return 77
    local, peer = ports()
    with tempfile.TemporaryDirectory(prefix="neost-tt-lan-") as tmp:
        folder = Path(tmp)
        rom = args.rom or folder / "boot.img"
        if args.rom is None:
            write_boot_rom(rom)
        base = [args.binary.resolve(), rom.resolve(), "--machine", "tt", "--mem", "2m",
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
    print("TT LAN PASS: two 68030 guests exchanged LLAP RTS, CTS and data with valid CRC")
    return 0


if __name__ == "__main__":
    sys.exit(main())
