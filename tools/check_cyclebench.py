#!/usr/bin/env python3
"""Cas limites du banc de cycles, avec cartouche et trace de test en répertoire privé."""
import contextlib
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import run_cyclebench as bench


class CycleBenchCases(unittest.TestCase):
    def setUp(self):
        stack = contextlib.ExitStack()
        self.addCleanup(stack.close)
        self.root = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        self.gold = self.root / "gold.json"
        self.gold.write_text('{"nop":14}')
        self.cart = self.root / "cyclebench_cart.bin"
        self.trace = self.root / "cyclebench.trace"
        self.labels = {"nop": "FA0020"}
        self.lines = [(0xFA0020 + 2 * (i % 2), 14 * (i // 2) + 4 * (i % 2)) for i in range(10)]
        self.stderr = b""
        self.emit_trace = True
        stack.enter_context(patch.multiple(bench, HEADLESS=Path(sys.executable), ROOT=self.root,
                                          OUT=self.root, GOLDEN=self.gold, CART=self.cart,
                                          TRACE=self.trace, MIN_ITERS=3))
        stack.enter_context(patch.object(bench, "run_timed", side_effect=self.simulate))
        stack.enter_context(contextlib.redirect_stdout(io.StringIO()))
        stack.enter_context(contextlib.redirect_stderr(io.StringIO()))

    def write_trace(self, path):
        with path.open("w") as out:
            for pc, cycle in self.lines:
                prefix = "" if cycle is None else f"cyc={cycle} "
                op = "dbra D7, $fa0020" if pc == 0xFA0022 else "nop"
                out.write(f"{prefix}{pc:08X}: {op}\n")

    def simulate(self, cmd, timeout, **kwargs):
        cart = Path(cmd[cmd.index("--cart") + 1])
        if "--frames" not in cmd:
            cart.write_bytes(b"fixture")
            Path(str(cart) + ".labels.json").write_text(json.dumps(self.labels))
        elif self.emit_trace:
            self.write_trace(Path(cmd[cmd.index("--trace") + 1]))
        return subprocess.CompletedProcess(cmd, 0, stdout=b"", stderr=self.stderr)

    def invoke(self, *args):
        with patch.object(sys, "argv", ["run_cyclebench.py", *args]):
            try:
                return bench.main()
            except SystemExit as exc:
                return exc.code

    def reject_update(self):
        before = self.gold.read_bytes()
        self.assertNotEqual(self.invoke("--update"), 0)
        self.assertEqual(self.gold.read_bytes(), before)

    def test_interpass_gaps(self):
        self.lines = [(pc, i * 4) for i, pc in enumerate([0xfa0020, 0xfa0022, 0xfa0030, 0xfa0040] * 5)]
        self.reject_update()

    def test_tied_periods(self):
        self.lines = [(pc, base + delta) for base in (0, 14, 30, 44, 60, 74, 90)
                      for pc, delta in ((0xfa0020, 0), (0xfa0022, 4))]
        self.reject_update()

    def test_clock_goes_backwards(self):
        self.lines.append((0xfa0040, 2))
        self.reject_update()

    def test_missing_clock(self):
        self.lines.append((0xfa0040, None))
        self.reject_update()

    def test_alias_labels(self):
        self.labels["add"] = self.labels["nop"].lower()
        self.reject_update()

    def test_halt_after_valid_loops(self):
        self.stderr = b"[headless] CPU halted (double bus/address error)"
        self.reject_update()

    def test_stale_trace(self):
        self.write_trace(self.trace)
        self.emit_trace = False
        self.reject_update()

    def test_extra_unreferenced_loop(self):
        self.labels["add"] = "FA0040"
        self.assertNotEqual(self.invoke(), 0)

    def test_empty_update(self):
        self.labels.clear()
        self.reject_update()

    def test_unknown_option(self):
        for option in ("--udpate", "--up"):
            with self.subTest(option=option):
                self.assertNotEqual(self.invoke(option), 0)

    def test_valid_capture(self):
        self.assertEqual(self.invoke(), 0)
        self.assertEqual(self.invoke("--update"), 0)
        self.assertEqual(json.loads(self.gold.read_text()), {"nop": 14})


if __name__ == "__main__":
    unittest.main()
