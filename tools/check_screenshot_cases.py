"""100 cas synthétiques du comparateur, sans ROM, média ni capture externe."""
import struct
import unittest
import zlib
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import compare_screenshot as cs


def chunk(kind, body=b""):
    return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))


def header(w=1, h=1, depth=8, color=2, compression=0, filtering=0, interlace=0):
    return b"\x89PNG\r\n\x1a\n" + chunk(
        b"IHDR", struct.pack(">IIBBBBB", w, h, depth, color, compression, filtering, interlace))


def pixels(raw):
    return chunk(b"IDAT", zlib.compress(raw))


END = chunk(b"IEND")
RGB = b"\x0a\x20\x0d"
RAW = b"\0" + RGB
DATA = pixels(RAW)
PLTE = chunk(b"PLTE", RGB)
NOTE = chunk(b"tEXt", b"key\0value")


class ScreenshotCases(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.image = Path(tmp.name) / "test.png"

    def test_filters(self):
        # 20 cas. Première ligne 10,20 puis 30,40. Les résidus de la seconde
        # ligne sont calculés à la main pour les cinq prédicteurs, canal par canal.
        for color, channels in [(0, 1), (2, 3), (4, 2), (6, 4)]:
            for index, residuals in enumerate([(30, 40), (30, 10), (20, 20), (25, 15), (20, 10)]):
                with self.subTest(color=color, predictor=index):
                    def row(kind, pair):
                        return bytes([kind]) + b"".join(bytes([v]) * channels for v in pair)
                    raw = row(0, (10, 20)) + row(index, residuals)
                    self.image.write_bytes(header(2, 2, color=color) + pixels(raw) + END)
                    expected = b"".join(bytes([v]) * 3 for v in (10, 20, 30, 40))
                    self.assertEqual(cs._read_png(self.image), (2, 2, expected))

    def test_valid_chunks(self):
        # 10 cas, dont des coupures dans l'en-tête et la somme de contrôle zlib.
        stream = zlib.compress(RAW)
        bodies = [DATA, NOTE + DATA, DATA + NOTE, PLTE + DATA, chunk(b"vpAg") + DATA]
        for i in (0, 1, 2, len(stream) - 1, len(stream)):
            bodies.append(chunk(b"IDAT", stream[:i]) + chunk(b"IDAT", stream[i:]))
        for body in bodies:
            with self.subTest(body=body):
                self.image.write_bytes(header() + body + END)
                self.assertEqual(cs._read_png(self.image), (1, 1, RGB))

    def reject(self, cases):
        for label, blob in cases.items():
            with self.subTest(case=label), patch.object(cs.subprocess, "run") as ffmpeg:
                self.image.write_bytes(blob)
                with self.assertRaises(ValueError):
                    cs._load_image(self.image)
                ffmpeg.assert_not_called()

    def test_invalid_headers(self):
        # 15 paramètres impossibles, à distinguer d'un format confié à ffmpeg.
        headers = [header(w=0), header(h=0), header(w=2**31), header(h=2**31),
                   header(compression=1), header(filtering=1), header(interlace=2)]
        headers += [header(color=c, depth=d) for c, d in
                    [(1, 8), (5, 8), (7, 8), (0, 3), (2, 4), (3, 16), (4, 1), (6, 2)]]
        self.reject({h[16:29].hex(): h + DATA + END for h in headers})

    def test_invalid_chunks(self):
        # 15 cas, CRC recalculés pour tester la structure elle-même.
        self.reject({
            "deux images": (header() + DATA + END) * 2,
            "octet final": header() + DATA + END + b"\0",
            "double fin": header() + DATA + END + END,
            "critique inconnu": header() + chunk(b"XABC") + DATA + END,
            "type non alphabétique": header() + chunk(b"x1Ab") + DATA + END,
            "IDAT disjoints": header() + DATA + NOTE + chunk(b"IDAT") + END,
            "IDAT vide avant coupure": header() + chunk(b"IDAT") + NOTE + DATA + END,
            "palette tardive": header() + DATA + PLTE + END,
            "palette double": header() + PLTE * 2 + DATA + END,
            "palette vide": header() + chunk(b"PLTE") + DATA + END,
            "palette incomplète": header() + chunk(b"PLTE", b"xx") + DATA + END,
            "palette trop longue": header() + chunk(b"PLTE", RGB * 257) + DATA + END,
            "gris avec palette": header(color=0) + PLTE + pixels(b"\0x") + END,
            "index sans palette": header(color=3) + pixels(b"\0\0") + END,
            "palette hors profondeur": header(color=3, depth=1) + chunk(b"PLTE", RGB * 3) + DATA + END,
        })

    def test_invalid_rasters(self):
        # 10 cas. Le CRC des blocs PNG reste juste même si le flux zlib est faux.
        stream = zlib.compress(RAW)
        cases = {"vide": pixels(b""), "court": pixels(RAW[:-1]), "long": pixels(RAW + b"x"),
                 "excès": pixels(bytes(65536)), "filtre 5": pixels(b"\x05" + RGB),
                 "filtre 255": pixels(b"\xff" + RGB), "sans données": chunk(b"IDAT"),
                 "zlib tronqué": chunk(b"IDAT", stream[:-1]),
                 "zlib corrompu": chunk(b"IDAT", stream[:-1] + bytes([stream[-1] ^ 1])),
                 "flux absent": NOTE}
        self.reject({k: header() + v + END for k, v in cases.items()})

    def test_ppm(self):
        # 10 cas, notamment le premier octet du raster qui ressemble à un séparateur.
        for sep in (b" ", b"\n", b"\r", b"\t", b"\r\n"):
            with self.subTest(separator=sep):
                self.assertEqual(cs.parse_p6(b"P6\n# test\n1 1\n255" + sep + RGB), (1, 1, RGB))
        for bad in (b"P3 1 1 255 ", b"P6 1 1 0 ", b"P6 0 1 255 ", b"P6 1 1 10 ", b"P6 1 2 255 "):
            with self.subTest(header=bad), self.assertRaises(ValueError):
                cs.parse_p6(bad + RGB)

    def test_zones(self):
        # 20 cas. Deux pixels différents sur la diagonale, deux pixels témoins.
        a, b = self.image.with_suffix(".ppm"), self.image.with_name("ref.ppm")
        prefix = b"P6 2 2 255\n"
        a.write_bytes(prefix + RGB + bytes(6) + RGB)
        b.write_bytes(prefix + bytes(12))
        for key in ("zones", "right_background"):
            for rect in [(-1, 0, 1, 1), (0, -1, 1, 1), (0, 0, 0, 1), (0, 0, 1, 0),
                         (0, 0, -1, 1), (0, 0, 1, -1), (2, 0, 1, 1), (0, 2, 1, 1)]:
                with self.subTest(key=key, rect=rect), self.assertRaises(ValueError):
                    cs.compare(a, b, "full", **{key: [rect]})
        first = (0, 0, 1, 1)
        for zones, expected in [([], 0), ([first, first], 1), (iter([first]), 1), ([(0, 0, 2, 2)], 2)]:
            with self.subTest(zones=zones):
                diff, total, info = cs.compare(a, b, "full", zones=zones)
                self.assertEqual((diff, total, info["tolerated"]), (2 - expected, 4, expected))


if __name__ == "__main__":
    unittest.main()
