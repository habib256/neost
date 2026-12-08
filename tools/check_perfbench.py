#!/usr/bin/env python3
"""Régressions du banc de débit, sans mesurer la vitesse de l'hôte de CI."""
import contextlib
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import run_perfbench as bench


class PerfbenchCases(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.ref = self.root / "ratios.json"
        self.ref.write_text(json.dumps({"boot": 1.0, "blitter": 1.0, "mfp": 1.0}))
        self.output = io.StringIO()
        for ctx in (patch.object(bench, "RATIOS", self.ref),
                    patch.object(bench, "HEADLESS", Path(sys.executable)),
                    contextlib.redirect_stdout(self.output), contextlib.redirect_stderr(self.output)):
            self.enter(ctx)

    def enter(self, ctx):
        result = ctx.__enter__()
        self.addCleanup(ctx.__exit__, None, None, None)
        return result

    def execute(self, *args):
        with patch.object(sys, "argv", ["run_perfbench.py", *args]):
            try:
                return bench.main()
            except SystemExit as exc:
                return exc.code

    def samples(self, *results):
        self.enter(patch.object(bench, "REPS", len(results)))
        self.enter(patch.object(bench, "run_timed", side_effect=[
            subprocess.CompletedProcess([], rc, b"", msg.encode()) for rc, msg in results
        ] * len(bench.LOADS)))

    video = "[headless] video: 416x276 @ 50 Hz"

    def test_failed_process(self):
        before = self.ref.read_bytes()
        self.samples((1, self.video))
        self.assertNotEqual(self.execute("--update-ratios"), 0)
        self.assertEqual(self.ref.read_bytes(), before)

    def test_halted_cpu(self):
        self.samples((0, self.video + "\n[headless] CPU halted"))
        self.assertNotEqual(self.execute("--update-ratios"), 0)

    def test_missing_refresh_in_one_sample(self):
        self.samples((0, self.video), (0, ""))
        self.assertNotEqual(self.execute("--update-ratios"), 0)

    def test_refresh_changes_between_repetitions(self):
        self.samples((0, self.video), (0, self.video.replace("50 Hz", "60 Hz")))
        self.assertNotEqual(self.execute("--update-ratios"), 0)

    def measurements(self, *ratios):
        return self.enter(patch.object(bench, "measure_all", side_effect=[
            {"boot": 1.0, "blitter": ratio, "mfp": 1.0} for ratio in ratios]))

    def test_missing_baseline(self):
        self.ref.unlink()
        self.measurements(1)
        self.assertNotEqual(self.execute(), 0)
        self.assertFalse(self.ref.exists())

    def test_missing_reference_load(self):
        self.ref.write_text('{"boot": 1, "blitter": 1}')
        self.measurements(1, 1)
        self.assertNotEqual(self.execute(), 0)

    def test_nan_reference(self):
        self.ref.write_text('{"boot": 1, "blitter": NaN, "mfp": 1}')
        self.measurements(1, 1)
        self.assertNotEqual(self.execute(), 0)

    def test_opposite_drift_on_retry(self):
        self.measurements(0.5, 1.5)
        self.assertEqual(self.execute(), 0)

    def test_repeated_drift_and_stable_control(self):
        for ratios, expected in (((0.5, 0.6), 1), ((1.0,), 0)):
            with self.subTest(ratios=ratios), patch.object(bench, "measure_all", side_effect=[
                    {"boot": 1.0, "blitter": ratio, "mfp": 1.0} for ratio in ratios]):
                self.assertEqual(self.execute(), expected)

    def test_external_binary_build_type(self):
        (self.root / "build").mkdir()
        (self.root / "build/CMakeCache.txt").write_text("CMAKE_BUILD_TYPE:STRING=Debug\n")
        with patch.object(bench, "ROOT", self.root):
            self.assertNotEqual(bench.host_info()["build_type"], "Debug")

    def test_json_without_budget(self):
        self.measurements(1)
        self.assertNotEqual(self.execute("--json"), 0)


if __name__ == "__main__":
    unittest.main()
