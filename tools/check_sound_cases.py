"""100 cas synthétiques du comparateur sonore, sans ROM ni musique."""
import math
import struct
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import patch

import compare_sound as sound


def msa_header(sectors=1, sides=1, first=0, last=0):
    return struct.pack(">5H", 0x0E0F, sectors, sides - 1, first, last)


def track(data):
    return struct.pack(">H", len(data)) + data


def run_length(n):
    return struct.pack(">BBH", 0xE5, 65, n)


def entry(name, size, cluster=2, attr=0):
    return struct.pack("<11sB14xHI", name, attr, cluster, size)


class SoundCases(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.work = Path(tmp.name)

    def test_shift_limit(self):
        # 20 cas : bord fermé, puis le flottant immédiatement inférieur.
        signal = [float((k * k + k * 5) % 37) for k in range(25)]
        for n in (1, 25, 201, 203, 402):
            delayed = [0.] * n + signal
            for sign in (-1, 1):
                a, b = (delayed, signal) if sign > 0 else (signal, delayed)
                limit = n / 25
                with self.subTest(n=n, sign=sign, included=True):
                    self.assertEqual(sound.best_shift(a, b, limit), (1., sign * limit))
                with self.subTest(n=n, sign=sign, included=False):
                    below = math.nextafter(limit, 0)
                    match = sound.best_shift(a, b, below)
                    self.assertTrue(match is None or abs(match[1]) <= below)

    def test_periodic(self):
        # 20 cas : une autre amplitude et un décalage continu ne déplacent
        # pas le signal. Une période plus loin, le recouvrement est moindre.
        for n in (32, 49, 78, 100):
            for gain in (.1, .3, 1.3, 3., 10.):
                with self.subTest(n=n, gain=gain):
                    a = [float(i % 7) for i in range(n)]
                    b = [100 + gain * v for v in a]
                    self.assertEqual(sound.best_shift(a, b, 1), (1., 0.))

    def test_verdict(self):
        # 20 cas : seuil de silence, proportion active, durée et corrélation.
        zero = [0.] * 50
        pulse = [31.] + zero[1:]
        weak = [30.] + zero[1:]
        ramp = [float(50 + i) for i in range(50)]
        flat = [100.] * 50
        for a, b, threshold, expected in [
            ([], ramp, .7, "error"), (ramp, [], .7, "error"),
            (zero, zero, .7, "silent"), (weak, weak, .7, "silent"),
            (zero, pulse, .7, "neost-silent"), (pulse, zero, .7, "hatari-silent"),
            (weak, pulse, .7, "neost-silent"), (pulse, weak, .7, "hatari-silent"),
            (pulse, pulse, 1., "ok"), (pulse + [0], pulse, .7, "neost-silent"),
            (pulse, pulse + [0], .7, "hatari-silent"), (flat, flat, .7, "inconclusive"),
            (flat, ramp, .7, "inconclusive"), (ramp, flat, .7, "inconclusive"),
            (ramp[:24], ramp, .7, "inconclusive"), (ramp, ramp[:24], .7, "inconclusive"),
            (ramp[:25], ramp, 1., "ok"), (ramp, ramp[::-1], -1., "ok"),
            (ramp[::-1], ramp, 0., "diverge"), (ramp, ramp, 1., "ok"),
        ]:
            args = SimpleNamespace(launch=False, window=0, min_corr=threshold)
            with self.subTest(expected=expected, lengths=(len(a), len(b))), \
                    patch.object(sound, "run_neost"), \
                    patch.object(sound, "run_hatari", side_effect=lambda d, args, w, p: p.touch()), \
                    patch.object(sound, "envelope", side_effect=[a, b]):
                self.assertEqual(sound.compare(self.work / "disk.st", args)["verdict"], expected)

    def test_msa(self):
        # 20 cas : piste brute, compressée ou mixte, géométrie et troncatures.
        path = self.work / "disk.MSA"
        h, packed, raw = msa_header(), track(run_length(512)), b"A" * 512
        for i, (data, expected) in enumerate([
            (h + packed, raw), (h + track(raw), raw), (h + track(b"A" + run_length(511)), raw),
            (msa_header(sides=2) + packed + track(bytes(512)), raw + bytes(512)),
            (msa_header(last=1) + packed * 2, raw * 2),
            (h[:2], None), (h, None), (h + b"\0", None), (h + packed[:-1], None),
            (h + track(raw)[:-1], None), (h + track(run_length(511)), None),
            (h + track(run_length(513)), None), (h + track(run_length(65535)), None),
            (h + track(b"\xe5"), None), (h + track(b"\xe5x\0"), None),
            (msa_header(sectors=0) + packed, None), (msa_header(sectors=57) + packed, None),
            (msa_header(sides=3) + packed * 3, None), (msa_header(first=1) + packed, None),
            (msa_header(last=1) + packed, None),
        ]):
            with self.subTest(case=i):
                path.write_bytes(data)
                self.assertTrue(sound.floppy_bytes(path) == expected, f"MSA case {i}")

    def test_launch(self):
        # 15 cas : une entrée non lançable plus grosse ne doit pas masquer GOOD.
        path = self.work / "disk.st"
        image = bytearray(8 * 512)
        struct.pack_into("<HBHBHH", image, 11, 512, 1, 1, 1, 16, 8)
        struct.pack_into("<H", image, 22, 1)
        image[512:518] = bytes.fromhex("f9 ff ff ff ff ff")
        image[1056:1088] = entry(b"GOOD    PRG", 4, 3)
        for i, (candidate, expected) in enumerate([
            (entry(b"LARGE   PRG", 8), "LARGE.PRG"), (entry(b"RUN     TOS", 5), "RUN.TOS"),
            (entry(b"TEST    APP", 4), "TEST.APP"), (entry(b"tiny    prg", 2), None),
            (entry(b"DATA    DAT", 8), None), (entry(b"DIR     PRG", 8, attr=16), None),
            (entry(b"LABEL   PRG", 8, attr=8), None), (entry(b"\xe5ELETED PRG", 8), None),
            (entry(b"        PRG", 8), None), (entry(b"A/B     PRG", 8), None),
            (entry(b"X\0Y     PRG", 8), None), (entry(b"BAD     PRG", 8, 0), None),
            (entry(b"BAD     PRG", 8, 1), None), (entry(b"BAD     PRG", 8, 7), None),
            (entry(b"HUGE    PRG", 4096), None),
        ]):
            with self.subTest(case=i):
                image[1024:1056] = candidate
                path.write_bytes(image)
                self.assertEqual(sound.main_program(path), "A:\\" + (expected or "GOOD.PRG"))

    def test_isolation(self):
        # 5 cas : le chemin donné au processus doit désigner une copie privée.
        args = SimpleNamespace(rom="emu.img", machine="st", mem="1m", frames=25, auto=None)
        for name in ("simple.st", "TWO.MSA", "a b.stx", "école.dim", "n.scp"):
            with self.subTest(name=name):
                src = self.work / name
                src.write_bytes(b"fixture")
                def capture(cmd, **kwargs):
                    disk = Path(cmd[cmd.index("--disk") + 1])
                    self.assertFalse(disk.samefile(src))
                    self.assertEqual((disk.suffix, disk.read_bytes()), (src.suffix, src.read_bytes()))
                    return SimpleNamespace(stderr=b"")
                with TemporaryDirectory() as work, patch.object(sound.subprocess, "run", side_effect=capture):
                    sound.run_neost(src, args, Path(work) / "n.wav")


if __name__ == "__main__":
    unittest.main()
