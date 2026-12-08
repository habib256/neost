#!/usr/bin/env python3
"""Régressions du générateur hôte, sur des arborescences temporaires."""
import contextlib
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import make_hd_image as hd


class HdImageCases(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.src = self.root / "source"
        self.src.mkdir()
        self.out = self.root / "disk.img"

    def generate(self, *opts, src=None):
        opts = opts or ("--no-driver",)
        argv = ["make_hd_image.py", "--size-mb", "6", *opts, "--", str(src or self.src), str(self.out)]
        with patch.object(sys, "argv", argv), contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            try:
                return hd.main()
            except SystemExit as exc:
                return exc.code

    def fake_tools(self):
        stack = contextlib.ExitStack()
        self.addCleanup(stack.close)
        stack.enter_context(patch.object(hd.shutil, "which", side_effect=lambda exe: exe))
        return stack.enter_context(patch.object(hd, "run", return_value=subprocess.CompletedProcess([], 0)))

    def test_existing_part_file(self):
        self.fake_tools()
        partial = self.out.with_suffix(".img.part")
        partial.write_bytes(b"other job")
        self.assertEqual(self.generate(), 0)
        self.assertEqual(partial.read_bytes(), b"other job")

    def test_output_inside_source(self):
        self.fake_tools()
        self.out = self.src / "disk.img"
        self.assertNotEqual(self.generate(), 0)
        self.assertFalse(self.out.exists())

    def test_directory_symlink(self):
        self.fake_tools()
        target = self.root / "outside"
        target.mkdir()
        (target / "DATA.TXT").touch()
        try:
            (self.src / "alias").symlink_to(target, target_is_directory=True)
        except OSError as exc:
            self.skipTest(f"Directory symlinks unavailable: {exc}")
        self.assertNotEqual(self.generate(), 0)
        self.assertFalse(self.out.exists())

    def test_directory_read_error(self):
        self.fake_tools()
        scan = os.scandir
        sub = self.src / "sub"
        sub.mkdir()
        def deny(path):
            if path == str(sub):
                raise PermissionError("test directory unreadable")
            return scan(path)
        with patch.object(os, "scandir", side_effect=deny):
            self.assertNotEqual(self.generate(), 0)
        self.assertFalse(self.out.exists())

    def test_missing_mmd(self):
        (self.src / "dir").mkdir()
        with patch.object(hd.shutil, "which", side_effect=lambda exe: None if exe == "mmd" else exe), \
                patch.object(hd, "run") as run:
            self.assertNotEqual(self.generate(), 0)
            run.assert_not_called()

    def test_donor_as_output(self):
        run = self.fake_tools()
        def copy_driver(cmd, **kwargs):
            if cmd[0] == "mcopy" and cmd[-2] == "::AHDI.SYS":
                Path(cmd[-1]).write_bytes(b"driver")
            return subprocess.CompletedProcess(cmd, 0)
        run.side_effect = copy_driver
        self.out.write_bytes(b"original donor")
        donor = (str(self.out), bytes(64), bytes(512), "AHDI.SYS", 1024)
        with patch.object(hd, "find_donor", return_value=donor):
            self.assertNotEqual(self.generate("--driver-from", str(self.out)), 0)
        self.assertEqual(self.out.read_bytes(), b"original donor")

    def test_conflicting_driver_options(self):
        self.fake_tools()
        self.assertNotEqual(self.generate("--driver-from", "donor.img", "--no-driver"), 0)

    def test_multibyte_batch(self):
        items = ["é" * 10, "ô" * 10]
        with patch.object(hd, "ARG_CHUNK", 32), patch.object(hd, "run") as run:
            hd.run_batched(["mcopy"], items, ["::"])
        self.assertEqual([call.args[0][1:-1] for call in run.call_args_list], [[s] for s in items])

    def test_uppercase_donor_extension(self):
        folder = self.root / "hd"
        folder.mkdir()
        candidate = folder / "DONOR.IMG"
        candidate.touch()
        with patch.object(hd, "__file__", str(self.root / "tools/make_hd_image.py")), \
                patch.object(hd, "probe_donor", return_value=("boot", "stage2", "AHDI.SYS", 1024)):
            self.assertEqual(hd.find_donor(None)[0], str(candidate))

    def test_dash_prefixed_source(self):
        run = self.fake_tools()
        src = self.root / "-songs"
        src.mkdir()
        (src / "TUNE.MID").touch()
        cwd = os.getcwd()
        try:
            os.chdir(self.root)
            self.assertEqual(self.generate(src="-songs"), 0)
        finally:
            os.chdir(cwd)
        args = next(call.args[0] for call in run.call_args_list if call.args[0][0] == "mcopy")
        self.assertFalse(args[-2].startswith("-"))


if __name__ == "__main__":
    unittest.main()
