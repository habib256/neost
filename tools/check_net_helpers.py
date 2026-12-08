#!/usr/bin/env python3
"""Régressions des aides réseau (net_localdns.py, net_gateway80.py) et d'appimage_ls.py
face à des paquets, des requêtes et des fichiers forgés. Tout reste sur 127.0.0.1."""
import contextlib
import io
from pathlib import Path
import socket
import struct
import tempfile
import threading
import unittest
import zlib

import appimage_ls
import net_gateway80 as gw
import net_localdns as dns


def query(name=b"\x07example\x03org\x00", flags=b"\x01\x00", count=b"\x00\x01"):
    return b"\x12\x34" + flags + count + bytes(6) + name + b"\x00\x01\x00\x01"


def quiet(function, *args, **kwargs):
    with contextlib.redirect_stdout(io.StringIO()):
        return function(*args, **kwargs)


class DnsCases(unittest.TestCase):
    def test_query_is_answered_with_the_gateway(self):
        resp = quiet(dns.reply, query(), resolve=lambda name: "203.0.113.9")
        self.assertEqual(resp[:2], b"\x12\x34")
        self.assertEqual(resp[2:4], b"\x81\x80")
        self.assertEqual(resp[-4:], bytes([10, 0, 2, 2]))

    def test_unknown_name_is_nxdomain(self):
        def missing(name):
            raise OSError("unknown")
        self.assertEqual(quiet(dns.reply, query(), resolve=missing)[2:4], b"\x81\x83")

    def test_response_packet_is_never_answered(self):
        self.assertIsNone(quiet(dns.reply, query(flags=b"\x81\x80"), resolve=lambda name: "x"))

    def test_malformed_questions(self):
        for packet in (query(name=b"\x07example"), query(name=b"\xc0\x0c"), query(name=b"\x00"),
                       query(name=b"\x40" + bytes(64) + b"\x00")):
            with self.assertRaises(ValueError):
                quiet(dns.reply, packet, resolve=lambda name: "x")
        self.assertIsNone(quiet(dns.reply, query(count=b"\x00\x02"), resolve=lambda name: "x"))
        self.assertIsNone(quiet(dns.reply, b"short", resolve=lambda name: "x"))

    def test_only_loopback_peers_are_served(self):
        self.assertTrue(dns.local_peer("127.0.0.1"))
        self.assertTrue(dns.local_peer("127.8.9.10"))
        for address in ("192.168.1.20", "10.0.2.2", "0.0.0.0", "not-an-address"):
            self.assertFalse(dns.local_peer(address))
            self.assertFalse(gw.local_peer(address))


class GatewayCases(unittest.TestCase):
    def test_host_header(self):
        self.assertEqual(gw.upstream_host(b"GET / HTTP/1.1\r\nhost: Example.org:8080\r\n\r\n"), "Example.org")
        self.assertIsNone(gw.upstream_host(b"GET / HTTP/1.0\r\n\r\n"))
        self.assertIsNone(gw.upstream_host(b"GET / HTTP/1.1\r\nHost: \r\n\r\n"))

    def test_this_machine_is_never_the_upstream(self):
        def resolver(address):
            return lambda *args: [(socket.AF_INET, socket.SOCK_STREAM, 6, "", (address, 80))]
        for address in ("127.0.0.1", "127.0.0.53", "0.0.0.0", "224.0.0.1"):
            self.assertIsNone(gw.upstream_address("name", resolver(address)))
        self.assertEqual(gw.upstream_address("name", resolver("203.0.113.9")), "203.0.113.9")
        self.assertIsNone(gw.upstream_address("name", lambda *args: []))

    def test_endless_header_is_dropped(self):
        a, b = socket.socketpair()
        self.addCleanup(a.close)
        self.addCleanup(b.close)
        got = []
        reader = threading.Thread(target=lambda: got.append(gw.read_head(b)))
        reader.start()
        chunk = b"X-Filler: " + b"a" * 4000 + b"\r\n"
        a.settimeout(2)                 # le lecteur a renoncé : le tampon plein ne bloque pas
        with contextlib.suppress(OSError):
            for _ in range(4 * gw.MAX_HEAD // len(chunk)):
                a.sendall(chunk)
        reader.join(5)
        self.assertFalse(reader.is_alive(), "read_head never gave up")
        self.assertEqual(got, [None])

    def test_complete_header_is_returned(self):
        a, b = socket.socketpair()
        self.addCleanup(a.close)
        self.addCleanup(b.close)
        a.sendall(b"GET / HTTP/1.1\r\nHost: example.org\r\n\r\n")
        self.assertTrue(gw.read_head(b).endswith(b"\r\n\r\n"))


def squashfs(blocks, dir_start=None, frag_start=None):
    """ELF factice + superbloc squashfs 4.0/gzip + blocs de métadonnées."""
    body = b"".join(struct.pack("<H", len(b) | (0 if packed else 0x8000)) + b for b, packed in blocks)
    sb = bytearray(96)
    sb[0:4] = b"hsqs"
    struct.pack_into("<I", sb, 12, 1 << 17)
    struct.pack_into("<HHHHHH", sb, 20, 1, 17, 0, 0, 4, 0)
    struct.pack_into("<Q", sb, 72, 96 if dir_start is None else dir_start)
    struct.pack_into("<Q", sb, 80, 96 + len(body) if frag_start is None else frag_start)
    return b"\x7fELF" + bytes(60) + bytes(sb) + body


class AppImageCases(unittest.TestCase):
    def names(self, data):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "x.AppImage"
            path.write_bytes(data)
            return appimage_ls.names_of(str(path))

    def test_names_are_listed(self):
        names = self.names(squashfs([(zlib.compress(b"\x00GPL-3.0.txt\x00neost\x00"), True), (b"\x01plain.name\x02", False)]))
        self.assertEqual(names, ["GPL-3.0.txt", "neost", "plain.name"])

    def test_inflated_block_is_bounded(self):
        bomb = zlib.compress(b"first.name\x00" + bytes(30 << 20) + b"hidden.name", 9)
        self.assertLess(len(bomb), 0x8000)
        raw = appimage_ls.metadata(squashfs([(bomb, True)]), 64 + 96, 64 + 96 + 2 + len(bomb))
        self.assertLessEqual(len(raw), appimage_ls.METADATA_BLOCK)
        self.assertEqual(self.names(squashfs([(bomb, True)])), ["first.name"])

    def test_tables_outside_the_file(self):
        block = [(zlib.compress(b"\x00some.name\x00"), True)]
        self.assertEqual(self.names(squashfs(block, frag_start=1 << 40)), ["some.name"])
        for kwargs in ({"dir_start": 1 << 40, "frag_start": 1 << 41}, {"dir_start": 200, "frag_start": 100}):
            with self.assertRaises(SystemExit):
                self.names(squashfs(block, **kwargs))


if __name__ == "__main__":
    unittest.main()
