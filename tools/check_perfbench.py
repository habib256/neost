#!/usr/bin/env python3
"""Régressions du banc de débit, sans mesurer la vitesse de l'hôte de CI."""
import contextlib
import io
import json
import math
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

    def test_video_lines(self):
        # 20 cas : ne pas confondre un diagnostic voisin et le bilan headless.
        for log, expected in [
            (self.video, 50), (self.video + "\r\n", 50), ("boot\n" + self.video + "\nend", 50),
            ("[headless] video: 640x480 @ 60 Hz", 60), ("[headless] video: 640x400 @ 71 Hz", 71),
            ("", None), ("video: 416x276 @ 50 Hz", None), ("[test] video: 1x1 @ 60 Hz", None),
            ("[headless] video: 0x276 @ 50 Hz", None), ("[headless] video: 416x0 @ 50 Hz", None),
            ("[headless] video: @ 50 Hz", None), ("[headless] video: 416x276 @ 0 Hz", None),
            (self.video + "foo", None), (self.video + " @ 60 Hz", None),
            (self.video.replace("50 Hz", "\n50 Hz"), None), (self.video.replace("50 Hz", "50\nHz"), None),
            (self.video + "\n" + self.video.replace("50", "60"), None),
            (self.video + "\n[headless] CPU halted", None), ("ignored " + self.video, None),
            ("[test] video: 1x1 @ 60 Hz\n" + self.video, 50),
        ]:
            result = subprocess.CompletedProcess([], 0, b"", log.encode())
            with self.subTest(log=log), patch.object(bench, "REPS", 1), \
                    patch.object(bench, "run_timed", return_value=result):
                if expected is None:
                    with self.assertRaises(ValueError):
                        bench.measure_load(["test.img"])
                else:
                    self.assertEqual(bench.measure_load(["test.img"])[1], expected)

    def test_clock(self):
        # 10 cas : la meilleure durée doit rester exploitable.
        result = subprocess.CompletedProcess([], 0, b"", self.video.encode())
        for elapsed in [0., -1., math.inf, -math.inf, math.nan, 1e-320, .25, 1., 2., 300.]:
            with self.subTest(elapsed=elapsed), patch.object(bench, "REPS", 1), \
                    patch.object(bench, "run_timed", return_value=result), \
                    patch.object(bench.time, "perf_counter", side_effect=[0., elapsed]):
                if not 0 < elapsed < math.inf or not math.isfinite(bench.FRAMES / elapsed):
                    with self.assertRaises(ValueError):
                        bench.measure_load(["test.img"])
                else:
                    self.assertEqual(bench.measure_load(["test.img"]), (bench.FRAMES / elapsed, 50))

    def test_reference_values(self):
        # 15 étalons invalides : aucun ne doit lancer de chronométrage.
        bad = ["null", "[]", "{}", "{", '{"boot":1,"boot":1,"blitter":1,"mfp":1}']
        bad += [json.dumps({"boot": v, "blitter": 1, "mfp": 1}) for v in (.99, 1.01, False, 0)]
        bad += [json.dumps({"boot": 1, "blitter": v, "mfp": 1})
                for v in (None, "1", True, math.inf, -1, 10**400)]
        for data in bad:
            with self.subTest(data=data), patch.object(bench, "measure_all", return_value={}) as capture:
                self.ref.write_text(data)
                self.assertEqual(self.execute(), 2)
                capture.assert_not_called()

    def test_tolerance_edges(self):
        # 20 cas : les deux bornes et le flottant extérieur le plus proche.
        for ref in (.3, .6, .7, .8881773122788034, 1.):
            lo, hi = ref * .75, ref * 1.25
            for value, bad in [(lo, False), (hi, False), (math.nextafter(lo, 0), True),
                               (math.nextafter(hi, math.inf), True)]:
                with self.subTest(ref=ref, value=value):
                    self.assertEqual(bench.compare({"mfp": value}, {"mfp": ref}), ["mfp"] if bad else [])

    def test_confirmation(self):
        # 10 cas : même charge et même sens requis aux deux passages.
        for first, second, status in [
            ((.5, 1), (.6, 1), 1), ((1.5, 1), (1.6, 1), 1), ((1, .6), (1, .5), 1),
            ((1, 1.5), (1, 1.6), 1), ((.5, 1), (1, .5), 0), ((1, 1.5), (1.5, 1), 0),
            ((.5, .5), (1.5, 1.5), 0), ((.5, 1.5), (1.5, 1.6), 1),
            ((.5, 1), (.75, 1), 0), ((1.5, 1), (1.25, 1), 0),
        ]:
            passes = [dict(boot=1., blitter=b, mfp=m) for b, m in (first, second)]
            with self.subTest(first=first, second=second), patch.object(bench, "measure_all", side_effect=passes):
                self.assertEqual(self.execute(), status)

    def test_budget_thresholds(self):
        # 10 cas : le facteur archivé doit permettre de retrouver le verdict.
        for fps in (1, 49.8, 49.99, 50, 50.01, 99.8, 99.99, 100, 100.01, 300):
            out = io.StringIO()
            with self.subTest(fps=fps), patch.object(bench, "host_info", return_value={}), \
                    patch.object(bench, "measure_load", return_value=(fps, 50)), contextlib.redirect_stdout(out):
                self.assertEqual(self.execute("--budget", "--json"), 0)
                data = json.loads(out.getvalue())
                expected = "insuffisant" if fps < 50 else "tenu-sans-marge" if fps < 100 else "confort"
                self.assertEqual(data["verdict"], expected)
                factors = [row["facteur_temps_reel"] for row in data["charges"]] + [data["pire_facteur"]]
                self.assertTrue(all((v >= 1, v >= 2) == (fps >= 50, fps >= 100) for v in factors))

    def test_disk_copies(self):
        # 10 cas : cinq charges, deux passages, sans toucher aux originaux.
        for key, _, args in bench.LOADS + bench.BUDGET_LOADS:
            source = bench.ROOT / args[args.index("--disk") + 1]
            for status in (0, 1):
                mounted = []

                def capture(cmd, *unused, **kw):
                    path = bench.ROOT / cmd[cmd.index("--disk") + 1]
                    mounted.append(path)
                    self.assertFalse(source.samefile(path))
                    self.assertEqual(path.read_bytes(), source.read_bytes())
                    return subprocess.CompletedProcess([], status, b"", self.video.encode())

                with self.subTest(key=key, status=status), patch.object(bench, "REPS", 1), \
                        patch.object(bench, "run_timed", side_effect=capture):
                    if status:
                        with self.assertRaises(ValueError):
                            bench.measure_load(args)
                    else:
                        bench.measure_load(args)
                    self.assertFalse(mounted[0].exists())

    def test_invalid_update(self):
        # 5 cas : ne jamais remplacer l'étalonnage par une passe invalide.
        before = self.ref.read_bytes()
        for value in (0., -1., math.nan, math.inf, False):
            ratios = dict(boot=1., blitter=value, mfp=1.)
            with self.subTest(value=value), patch.object(bench, "measure_all", return_value=ratios):
                self.ref.write_bytes(before)
                self.assertEqual(self.execute("--update-ratios"), 2)
                self.assertEqual(self.ref.read_bytes(), before)

    def test_threshold_display(self):
        for factor in (.9999, 1., 1.9999, 2.):
            shown = float(bench.factor_text(factor))
            self.assertEqual((shown >= 1, shown >= 2), (factor >= 1, factor >= 2))

    def test_update_replace_failure(self):
        before = self.ref.read_bytes()
        self.measurements(.9)
        with patch.object(Path, "replace", side_effect=OSError("write failed")):
            self.assertEqual(self.execute("--update-ratios"), 2)
        self.assertEqual(self.ref.read_bytes(), before)
        self.assertEqual(list(self.root.iterdir()), [self.ref])


if __name__ == "__main__":
    unittest.main()
