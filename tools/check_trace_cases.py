"""Cent cas de comparaison CPU sur traces synthétiques, sans ROM ni oracle."""
import io
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from unittest.mock import patch

import trace_diff as td


def neo(pc=0x1000, regs=""):
    return f"{pc:08X}: nop {regs}\n"


def hat(pc=0x1000, cycle=10):
    return f"cpu video_cyc=12 12@0 {cycle} : {pc:08x} 4e71 nop"


N = neo()
R = neo(regs="D0=00000001 SR=2700")
H = hat()
D = "  D0 00000001"
P = "00001000 4e71 nop"
END = "Next PC: 00001002"


class TraceCases(unittest.TestCase):
    def command(self, left, right, args, expected):
        with tempfile.TemporaryDirectory() as tmp:
            a, b = Path(tmp) / "a", Path(tmp) / "b"
            a.write_text(left)
            b.write_text(right)
            with patch.object(sys, "argv", ["trace_diff", str(a), str(b), *args]), \
                    redirect_stdout(io.StringIO()) as out, redirect_stderr(io.StringIO()) as err:
                try:
                    code = td.main()
                except SystemExit as exc:
                    code = exc.code if isinstance(exc.code, int) else 1
            self.assertEqual(code, expected, out.getvalue() + err.getvalue())

    def invalid_pc(self, text):
        self.command(N, N, ["--align-pc", text], 2)

    def options(self, args):
        self.command("cyc=0 " + N + "cyc=4 " + N, "cyc=0 " + N + "cyc=4 " + N, args, 2)

    def flow(self, a, b, expected, *args):
        self.command(a, b, args, expected)

    def registers(self, a, b, expected):
        self.command(a, b, ["--regs"], expected)

    def fields(self, text, expected):
        ins = td.Insn(0, "")
        ins.parse_regs(text)
        self.assertEqual(ins.regs, expected)

    def detect(self, line, expected):
        self.assertEqual(td.detect_format([line]), expected)

    def dumps(self, lines, expected):
        ins = td.parse_hatari(lines)
        self.assertEqual([(i.pc, i.cyc, i.regs.get("D0")) for i in ins], expected)

    def periods(self, left, right, expected):
        def sample(clocks):
            return [td.Insn(0x1000, "", t) for t in clocks]
        with redirect_stdout(io.StringIO()) as out:
            result = td.report_periods(sample(left), sample(right), ["1000"], False)
        self.assertEqual(result, expected, out.getvalue())

    def gaps(self, clocks, expected):
        self.periods(clocks, clocks, expected)

    def alignment(self, pc, expected):
        self.command(neo(2) + N, neo(4) + N, ["--align-pc", pc], expected)


CASES = {
    "invalid_pc": [(s,) for s in ("", "xyz", "-1", "+1000", "10_00", "0x", "$", "100000000", " 1000", "1000:")],
    "options": [
        (["-C", "-1"],), (["--context", "abc"],), (["--periods", "wrong"],),
        (["--periods", "1000", "0x"],), (["--periods", "100000000"],),
        (["--periods", "1000", "--regs"],), (["--periods", "1000", "--allow-prefix"],),
        (["--periods"],), (["--neost-format", "unknown"],), (["--hatari-format", "auto"],)],
    "flow": [
        (N, N, 0), (N, H, 0), (N, neo(2), 1), (N, N + N, 1), (N + N, N, 1),
        (N, N + N, 0, "--allow-prefix"), (N, neo(2) + N, 1, "--allow-prefix"),
        ("", N, 1, "--neost-format", "neost", "--allow-prefix"),
        (N + neo(2), N + neo(4), 1, "-C", "0"), ("﻿" + N + neo(2), N + neo(2), 0)],
    "registers": [
        (N, N, 1), (R, N, 1), (N, R, 1), (R, R, 0), (R, neo(regs="D0=00000002"), 1),
        (R, neo(regs="A0=00000001"), 1), (R, neo(regs="SR=2701"), 1),
        (R, neo(regs="SR=2700"), 0), (R, "\n".join([D, P, END]), 0),
        (R, "\n".join([D, P, END, H]), 0)],
    "fields": [
        ("D0=ffffffff", {"D0": 0xffffffff}), ("A7 00000000", {"A7": 0}),
        ("SR\t2700", {"SR": 0x2700}), ("D4\tabcdef01", {"D4": 0xabcdef01}),
        ("D0 D0=00000001", {"D0": 1}), ("USP=00000003 MMUSR=2700", {}),
        ("A8=00000000", {}), ("D1=000000000", {}), ("SR=27000", {}),
        ("D3 = 0000000A SR = 000F", {"D3": 10, "SR": 15})],
    "detect": [
        ("00001000: 4e71 nop", "hatari"), ("001000: 60ff bra", "hatari"),
        ("$001000 : 4e71 nop", "hatari"), (P, "hatari"), (H, "hatari"),
        ("00001000: add d0,d1", "neost"), ("00001000: abcd d0,d1", "neost"),
        ("cyc=0 00001000: nop", "neost"), ("(01001000) 00001000 4e71 nop", "hatari"),
        ("00001000 123 nop", None)],
    "dumps": [
        ([D, P, END], [(4096, None, 1)]), ([D, P, END, H], [(4096, 10, 1)]),
        ([D, P, END, hat(2), H], [(2, 10, None), (4096, 10, None)]),
        ([D, P, H], [(4096, 10, None)]), ([D, H, hat(2, 14)], [(4096, 10, None), (2, 14, None)]),
        ([D, P, END, D, H], [(4096, 10, None)]),
        ([H, D, P], [(4096, 10, None)]),
        (["  D0=00000001", P, END, H], [(4096, 10, 1)]),
        ([D, P, "  Next PC: 00001002", H], [(4096, 10, 1)]),
        ([H.replace("00001000", "(01001000) 00001000")], [(0x1001000, 10, None)])],
    "periods": [
        ([0, 4], [10, 14], 0), ([0, 4], [0, 8], 1), ([0], [0, 4], 1),
        ([0, 4], [0], 1), ([0, 4, 8, 20], [0, 4], 0), ([0, 4], [0, 4, 8, 20], 0),
        ([0, 4, 12], [0, 4], 1), ([0, 4], [0, 4, 12], 1),
        ([0, 4, 12], [0, 4, 12], 1), ([0, 4, 8, 16, 24], [0, 4, 8], 1)],
    "gaps": [
        ([0, 0], 1), ([4, 0], 1), ([4, 8, 6, 10], 1), ([0, 4, 4, 8], 1),
        ([0, 4, None, 12, 16], 1), ([None, 4, 8], 1), ([0, 4, None], 1),
        ([0, 4, 8], 0), ([2**32, 2**32 + 8], 0), ([0, 4, 16, 20], 0)],
    "alignment": [(s, 0) for s in ("1000", "001000", "00001000", "0x1000", "0X1000", "$1000")]
                 + [(s, 1) for s in ("2", "4", "0", "FFFFFFFF")],
}


for name, cases in CASES.items():
    for index, case in enumerate(cases, 1):
        def test(self, method=name, values=case):
            with self.subTest(case=values):
                getattr(self, method)(*values)

        setattr(TraceCases, f"test_{name}_{index:02}", test)

if __name__ == "__main__":
    unittest.main()
