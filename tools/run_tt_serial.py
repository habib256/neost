#!/usr/bin/env python3
"""Ports série du TT : Serial 1 (USART du MFP2), canal A du SCC sur Serial 2 ou LAN, et
modem Hayes sur Modem 2 (canal B du SCC) contre un serveur TCP local : numérotation,
DCD dans RR0, chute de DTR (WR5), appel entrant (RING, RI sur GPIP3 du MFP2, ATA)."""
import argparse
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import threading

from timing_extended import Assembler
from run_tt_probes import write_boot_rom

ROOT = Path(__file__).resolve().parent.parent
MFP2 = 0xFA81                     # GPIP du second MFP ; registres impairs à +2
SCC_CONTROL, SCC_DATA, MARKER = 0x8C81, 0x8C83, 0x1000
SCC_B_CONTROL, SCC_B_DATA = 0x8C85, 0x8C87
SERIAL1, SERIAL2, LAN, MODEM2 = b"S1!", b"AB", b"XY", b"MODEM2"


def program():
    a = Assembler()

    def scc(reg, value, control=SCC_CONTROL):
        a.byte(control, reg)
        a.byte(control, value)

    def psg_bit(reg, mask, high):
        a.byte(0x8800, reg)
        a.w(0x1038, 0x8800)           # MOVE.B registre PSG,D0
        a.w(0x0000 if high else 0x0200, mask if high else 0xFF ^ mask)  # ORI.B / ANDI.B
        a.w(0x11C0, 0x8802)           # MOVE.B D0,PSG data

    def scc_send(tag, payload, control=SCC_CONTROL, data=SCC_DATA):
        for i, byte in enumerate(payload):
            a.label(f"{tag}{i}")
            a.w(0x0838, 2, control)   # BTST #2,RR0 : tampon d'émission vide
            a.branch(0x6700, f"{tag}{i}")
            a.byte(data, byte)
        a.label(f"{tag}_sent")
        a.byte(control, 1)            # RR1
        a.w(0x0838, 0, control)       # BTST #0 : All Sent
        a.branch(0x6700, f"{tag}_sent")

    a.w(0x46FC, 0x2700)
    # [B] MC68901 § 6 : Timer D /4, compte 1, horloge USART /16, 8 bits, un stop.
    a.byte(MFP2 + 0x1C, 0x01)             # TCDCR ($FFFA9D)
    a.byte(MFP2 + 0x24, 0x01)             # TDDR ($FFFAA5)
    a.byte(MFP2 + 0x28, 0x88)             # UCR ($FFFAA9)
    a.byte(MFP2 + 0x2C, 0x01)             # TSR ($FFFAAD) : émetteur actif
    for i, byte in enumerate(SERIAL1):
        a.label(f"mfp{i}")
        a.w(0x0838, 7, MFP2 + 0x2C)       # BTST #7,TSR : tampon vide
        a.branch(0x6700, f"mfp{i}")
        a.byte(MFP2 + 0x2E, byte)         # UDR ($FFFAAF)
    a.label("mfp_done")
    a.w(0x0838, 7, MFP2 + 0x2C)
    a.branch(0x6700, "mfp_done")
    # [B] Zilog UM010902-0609 : asynchrone x16, 8 bits, BRG sur PCLK.
    for reg, value in [(9, 0x80), (4, 0x44), (3, 0xC0), (5, 0x68), (11, 0x50),
                       (12, 6), (13, 0), (14, 0x02), (14, 0x03), (3, 0xC1), (5, 0x68)]:
        scc(reg, value)
    psg_bit(7, 0x40, True)                # port A du PSG en sortie
    psg_bit(14, 0x80, True)               # PA7 haut : canal A sur Serial 2
    scc_send("ser2_", SERIAL2)
    psg_bit(14, 0x80, False)              # PA7 bas : canal A sur la prise LAN
    scc_send("lan_", LAN)
    psg_bit(14, 0x80, True)
    for reg, value in [(9, 0x40), (4, 0x44), (5, 0x68), (11, 0x50),
                       (12, 6), (13, 0), (14, 0x02), (14, 0x03)]:
        scc(reg, value, SCC_B_CONTROL)
    scc_send("modem2_", MODEM2, SCC_B_CONTROL, SCC_B_DATA)
    a.address(MARKER, 0x53455231)         # « SER1 »
    a.label("done"); a.w(0x4E72, 0x2700); a.branch(0x6000, "done")
    return a.finish()


RESULTS, BUFFER = 0x1000, 0x1100
HELLO, PING, BYE = b"HELLO!", b"PING", b"BYE!"


def modem_program(port):
    a = Assembler()

    def scc(reg, value):
        a.byte(SCC_B_CONTROL, reg)
        a.byte(SCC_B_CONTROL, value)

    def store_rr0(slot):
        # [B] Zilog UM010902-0609 p.56 : « Reset Ext/Status » rouvre le latch de DCD.
        a.byte(SCC_B_CONTROL, 0x10)
        a.byte(SCC_B_CONTROL, 0x10)
        a.w(0x1038, SCC_B_CONTROL)        # MOVE.B RR0,D0
        a.w(0x11C0, RESULTS + slot)       # MOVE.B D0,résultat

    def store_gpip(slot):
        a.w(0x1038, 0xFA81)               # MOVE.B GPIP du MFP2,D0
        a.w(0x11C0, RESULTS + slot)

    def recv_until(char):
        a.w(0x123C, char)                 # MOVE.B #char,D1
        a.branch(0x6100, "recv")          # BSR recv

    def send(name):
        a.branch(0x43FA, name)            # LEA chaîne(PC),A1
        a.branch(0x6100, "send")          # BSR send

    a.w(0x46FC, 0x2700)
    a.w(0x41F8, BUFFER)                   # LEA tampon.W,A0
    # [B] Zilog UM010902-0609 : asynchrone x16, 8 bits, BRG sur PCLK ; WR5 D7 = DTR.
    for reg, value in [(9, 0x40), (4, 0x44), (3, 0xC0), (5, 0xE8), (11, 0x50),
                       (12, 6), (13, 0), (14, 0x02), (14, 0x03), (3, 0xC1)]:
        scc(reg, value)
    store_rr0(0)                          # pas de porteuse : DCD absente
    send("dial")
    recv_until(ord("!"))                  # écho, CONNECT, puis HELLO! du serveur
    store_rr0(1)                          # porteuse : DCD présente
    send("ping")
    a.label("all_sent")
    a.byte(SCC_B_CONTROL, 1)              # RR1
    a.w(0x0838, 0, SCC_B_CONTROL)         # BTST #0 : All Sent
    a.branch(0x6700, "all_sent")
    scc(5, 0x68)                          # DTR retombe : &D2 raccroche
    # [B] Hayes 44-012, p. PDF 39 (1-28), V1 : chaque code de résultat est entre deux CR LF.
    recv_until(ord("\n")); recv_until(ord("\n"))    # NO CARRIER
    store_rr0(2)
    scc(5, 0xE8)                          # DTR revient
    recv_until(ord("\n")); recv_until(ord("\n"))    # RING
    store_gpip(3)                         # RI assertée : GPIP3 bas
    send("ata")
    recv_until(ord("!"))                  # écho, CONNECT, puis BYE! de l'appelant
    store_rr0(4)
    store_gpip(5)                         # décroché : RI relâchée
    a.address(RESULTS + 0xFC, 0x4D4F4432) # « MOD2 »
    a.label("done"); a.w(0x4E72, 0x2700); a.branch(0x6000, "done")

    a.label("recv")                       # reçoit jusqu'à D1 inclus, dans (A0)+
    a.w(0x0838, 0, SCC_B_CONTROL)         # BTST #0,RR0 : caractère reçu
    a.branch(0x6700, "recv")
    a.w(0x1038, SCC_B_DATA)               # MOVE.B donnée,D0
    a.w(0x10C0)                           # MOVE.B D0,(A0)+
    a.w(0xB001)                           # CMP.B D1,D0
    a.branch(0x6600, "recv")
    a.w(0x4E75)
    a.label("send")                       # émet la chaîne (A1) terminée par zéro
    a.w(0x1019)                           # MOVE.B (A1)+,D0
    a.branch(0x6700, "send_end")
    a.label("send_wait")
    a.w(0x0838, 2, SCC_B_CONTROL)         # BTST #2,RR0 : tampon d'émission vide
    a.branch(0x6700, "send_wait")
    a.w(0x11C0, SCC_B_DATA)
    a.branch(0x6000, "send")
    a.label("send_end")
    a.w(0x4E75)
    for name, text in [("dial", b"ATDT127.0.0.1:%d\r" % port), ("ping", PING), ("ata", b"ATA\r")]:
        a.label(name)
        a.code.extend(text + b"\0")
        if len(a.code) & 1:
            a.code.append(0)
    return a.finish()


def free_port():
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


def modem_check(binary, d):
    """Modem 2 du TT : le serveur répond à l'ATDT, puis rappelle le modem sur son port d'écoute."""
    server = socket.socket()
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind(("127.0.0.1", 0))
    server.listen(1)
    server.settimeout(60)
    listen_port = free_port()
    seen = {}

    def peer():
        try:
            conn, _ = server.accept()
            conn.settimeout(30)
            conn.sendall(HELLO)
            got = b""
            while True:
                chunk = conn.recv(64)
                if not chunk:
                    break                 # le modem a raccroché sur la chute de DTR
                got += chunk
            seen["ping"] = got
            conn.close()
            call = socket.create_connection(("127.0.0.1", listen_port), timeout=30)
            call.sendall(BYE)
            seen["called"] = True
            call.settimeout(30)
            try:
                call.recv(64)             # garde l'appel jusqu'à la fin de l'émulation
            except OSError:
                pass
            call.close()
        except OSError as e:
            seen["error"] = repr(e)

    thread = threading.Thread(target=peer, daemon=True)
    thread.start()
    rom, cart, dump = d / "boot.img", d / "modem.bin", d / "modem_results.bin"
    write_boot_rom(rom)
    cart.write_bytes(modem_program(server.getsockname()[1])[0])
    result = subprocess.run([binary.resolve(), rom, "--machine", "tt", "--mem", "2m", "--no-disk",
                             "--cart", cart, "--modem", "--modem-port", "modem2",
                             "--modem-listen", str(listen_port), "--frames", "600",
                             "--dump-at", "599", f"{RESULTS:x}", "512", dump],
                            capture_output=True, text=True, timeout=180)
    server.close()
    thread.join(5)
    log = result.stdout + result.stderr
    if result.returncode or not dump.exists():
        raise SystemExit(f"TT modem FAIL: headless exit {result.returncode}\n{log[-3000:]}")
    data = dump.read_bytes()
    received = data[BUFFER - RESULTS:].split(b"\0", 1)[0]
    if data[0xFC:0x100] != b"MOD2":
        raise SystemExit(f"TT modem FAIL: guest did not finish; received {received!r}, peer {seen}\n{log[-2000:]}")
    rr0_idle, rr0_call, rr0_hung, gpip_ring, rr0_answer, gpip_answer = data[0:6]
    problems = []
    if rr0_idle & 0x08: problems.append(f"DCD present before the call (RR0 ${rr0_idle:02X})")
    if not rr0_call & 0x08: problems.append(f"DCD absent during the call (RR0 ${rr0_call:02X})")
    if rr0_hung & 0x08: problems.append(f"DCD present after the DTR drop (RR0 ${rr0_hung:02X})")
    if gpip_ring & 0x08: problems.append(f"RI not seen on MFP2 GPIP3 while ringing (${gpip_ring:02X})")
    if not rr0_answer & 0x08: problems.append(f"DCD absent after ATA (RR0 ${rr0_answer:02X})")
    if not gpip_answer & 0x08: problems.append(f"RI still asserted after ATA (${gpip_answer:02X})")
    if seen.get("ping") != PING: problems.append(f"server received {seen.get('ping')!r}, not {PING!r}")
    want = [b"CONNECT", HELLO, b"NO CARRIER", b"RING", b"ATA\r", BYE]
    pos = 0
    for token in want:
        found = received.find(token, pos)
        if found < 0:
            problems.append(f"{token!r} missing in the order expected")
            break
        pos = found + len(token)
    if problems:
        raise SystemExit("TT modem FAIL: " + "; ".join(problems) + f"\nreceived {received!r}")
    print("TT modem PASS: Modem 2 dials, DCD follows the carrier, DTR drop hangs up, "
          "incoming call rings RI on GPIP3 and ATA answers")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--binary", type=Path, default=ROOT / "build" /
                   ("neost-headless.exe" if sys.platform == "win32" else "neost-headless"))
    p.add_argument("--no-modem", action="store_true",
                   help="skip the Modem 2 case (build without NEOST_WITH_NET)")
    args = p.parse_args()
    with tempfile.TemporaryDirectory(prefix="neost-tt-serial-") as tmp:
        d = Path(tmp)
        rom, cart, marker = d / "boot.img", d / "cart.bin", d / "marker.bin"
        write_boot_rom(rom)
        cart.write_bytes(program()[0])
        s1, sa, sb = d / "serial1.bin", d / "scc_a.bin", d / "scc_b.bin"
        result = subprocess.run([args.binary.resolve(), rom, "--machine", "tt", "--mem", "2m", "--no-disk",
                                 "--cart", cart, "--frames", "40", "--dump-at", "39", f"{MARKER:x}", "4", marker,
                                 "--serial1-dump", s1, "--scc-a-dump", sa, "--scc-dump", sb],
                                capture_output=True, text=True, timeout=60)
        log = result.stdout + result.stderr
        if result.returncode or marker.read_bytes() != b"SER1":
            raise SystemExit(f"TT serial FAIL: guest did not finish\n{log[-3000:]}")
        got = (s1.read_bytes(), sa.read_bytes(), sb.read_bytes())
        if got != (SERIAL1, SERIAL2, MODEM2):
            raise SystemExit(f"TT serial FAIL: Serial 1 {got[0]!r}, Serial 2 {got[1]!r}, Modem 2 {got[2]!r}")
    print("TT serial PASS: Serial 1 (MFP2 USART), Serial 2 with PA7 high, LAN excluded, Modem 2 captured separately")
    if args.no_modem:
        return 0
    with tempfile.TemporaryDirectory(prefix="neost-tt-modem-") as tmp:
        modem_check(args.binary, Path(tmp))
    return 0


if __name__ == "__main__":
    sys.exit(main())
