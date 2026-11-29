#!/usr/bin/env python3
"""Vérifie le verdict du banc GEMDOS avec des journaux série synthétiques."""
import contextlib
import io
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import Mock, patch

import run_gemdos_ab as bench


def main():
    rom = "tos104us.img"
    relative = "001B 00000000 1234567890ABCDEF\r\n"
    memory = "".join(f"{key:04X} 00010000\r\n" for key in (0x10, 0x12, 0x14, 0x16, 0x22, 0x24, 0x26))
    complete = {
        "f": "00F2 00000000\r\n", "g": "00F2 00000000\r\n",
        "ra": relative, "rc": relative, "h": "0031 00000000\r\n",
        "l": memory + "0032 0000FF00\r\n0034 0000FE00\r\n",
    }
    cases = [
        ("complete serial records", "f", complete["f"], 0, 0),
        ("headless exited with code 9", "f", complete["f"], 9, 1),
        ("relative program stopped at Pexec", "ra", "0014 00010000\r\n", 0, 1),
        ("truncated final dump", "rc", "001B 00000000 12345678\r\n", 0, 1),
        ("both Ptermres measurements absent", "l", memory, 0, 1),
        ("first Ptermres measurement absent", "l", memory + "0034 0000FE00\r\n", 0, 1),
    ]
    with TemporaryDirectory() as folder:
        root = Path(folder)
        (root / "roms").mkdir()
        (root / "roms" / rom).touch()  # Active le parcours Ptermres, sans vraie ROM.
        argv = ["run_gemdos_ab.py", "--out", str(root / "runs"), rom]
        for name, target, serial, status, expected in cases:
            def headless(cmd, **kwargs):
                dst = Path(cmd[cmd.index("--serial-dump") + 1])
                job = dst.parent.name.split("_", 1)[0]
                dst.write_bytes((serial if job == target else complete[job]).encode("ascii"))
                proc = Mock()
                proc.wait.return_value = status if job == target else 0
                return proc

            output = io.StringIO()
            with patch.object(bench, "ROOT", str(root)), patch.object(sys, "argv", argv), \
                    patch.object(bench.subprocess, "Popen", headless), contextlib.redirect_stdout(output):
                result = bench.main()
            if result != expected:
                print(f"FAIL {name}: expected {expected}, got {result}\n{output.getvalue()}")
                return 1
            print(f"OK   {name}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
