#!/usr/bin/env python3
"""Teste le bilan des paliers avec des étalons simulés, sans média privé."""
import contextlib
import io
import json
import re
import shlex
import sys
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import run_all
import run_etalons
from suite_result import PREFIX


class CoverageTests(unittest.TestCase):
    def check_cases(self, passed, failed, skipped, status, suite_rc, tier_rc):
        entries = [
            {"id": f"case{i}", "name": name, "type": "glue_selftest"}
            for i, name in enumerate(["pass"] * passed + ["fail"] * failed + ["skip"] * skipped)
        ]

        def run_one(entry, args):
            if entry["name"] == "skip":
                run_etalons.SKIPPED_ROM.append(entry["id"])
            return entry["name"] != "fail"

        output = io.StringIO()
        with patch.object(sys, "argv", ["run_etalons.py", "--jobs", "1"]), \
             patch.multiple(run_etalons, HEADLESS=run_etalons.MANIFEST, SKIPPED_ROM=[]), \
             patch.object(run_etalons, "load_manifest", return_value=entries), \
             patch.object(run_etalons, "run_one", side_effect=run_one), \
             contextlib.redirect_stdout(output):
            self.assertEqual(run_etalons.main(), suite_rc)

        result, = [line for line in output.getvalue().splitlines() if line.startswith(PREFIX)]
        self.assertEqual(json.loads(result[len(PREFIX):]), {"executed": passed + failed, "skipped": skipped})
        # Le palier ne reçoit aucun des messages humains de la sous-suite.
        cmd = [sys.executable, "-c", "import sys; print(sys.argv[1]); sys.exit(int(sys.argv[2]))",
               result, str(suite_rc)]
        summary = io.StringIO()
        with contextlib.redirect_stdout(summary):
            self.assertEqual(run_all.run_tier([("pixels", "Pixels", cmd)], tier="full"), tier_rc)
        self.assertIn(f"Pixels — {passed + failed} exécutés, {skipped} sautés ({status})", summary.getvalue())

    def test_partial(self):
        self.check_cases(2, 0, 1, "PARTIELLE", 77, 0)

    def test_all_skipped(self):
        self.check_cases(0, 0, 3, "SAUTÉE", 77, 0)

    def test_failure_with_skip(self):
        self.check_cases(0, 1, 1, "ÉCHEC", 1, 1)


class ReplayTests(unittest.TestCase):
    def invoke(self, *args):
        output = io.StringIO()
        with patch.object(sys, "argv", ["tools/run_all.py", *args]), contextlib.redirect_stdout(output):
            rc = run_all.main()
        return rc, output.getvalue()

    def test_ids_are_unique_and_safe_to_paste(self):
        ids = [step[0] for step in run_all.FULL + run_all.GUI_STEPS + run_all.GUI_FULL_STEPS]
        if run_all._net_off:
            ids.extend(step[0] for step in run_all.NAT_STEPS)
        self.assertEqual(len(ids), len(set(ids)))
        self.assertTrue(all(re.fullmatch(r"[a-z0-9]+(?:-[a-z0-9]+)*", value) for value in ids))

    def test_failure_commands_replay_only_the_failed_steps(self):
        steps = [(key, key.upper(), [sys.executable, "-c", f"raise SystemExit({code})"])
                 for key, code in (("one", 1), ("two", 2), ("absent", 77), ("success", 0))]
        # L'appel au palier complet doit rester fictif même si le bureau est
        # disponible. Sinon les essais Workstation et carte de chaleur démarrent ici.
        with patch.multiple(run_all, FULL=steps, GUI_STEPS=[], GUI_FULL_STEPS=[]):
            rc, log = self.invoke("--tier", "full")
            self.assertEqual(rc, 1)
            commands = [shlex.split(line) for line in log.splitlines()
                        if line.strip().startswith("python3 tools/run_all.py ")]
            self.assertEqual([cmd[-1] for cmd in commands], ["one", "two"])
            for cmd in commands:
                rc, replay = self.invoke(*cmd[2:])
                self.assertEqual(rc, 1)
                self.assertEqual(re.findall(r"^########## (.+) ##########$", replay, re.M),
                                 [cmd[-1].upper()])

    def test_gui_image_regenerates_its_input(self):
        with TemporaryDirectory() as tmp:
            image = Path(tmp) / "boot.ppm"
            image.write_text("stale")
            producer = [sys.executable, "-c",
                        "from pathlib import Path; import sys; p = Path(sys.argv[1]); "
                        "assert not p.exists(); p.write_text('fresh')", str(image)]
            consumer = [sys.executable, "-c",
                        "from pathlib import Path; import sys; assert Path(sys.argv[1]).read_text() == 'fresh'",
                        str(image)]
            gui = [("gui-boot", "boot", producer), ("gui-boot-image", "image", consumer)]
            with patch.multiple(run_all, FULL=[], GUI_STEPS=gui, FRESH_OUTPUTS={"gui-boot": image}), \
                 patch.object(run_all, "gui_available", return_value=None):
                rc, log = self.invoke("--tier", "full", "--step", "gui-boot-image")
            self.assertEqual(rc, 0, log)
            self.assertEqual(image.read_text(), "fresh")


if __name__ == "__main__":
    unittest.main()
