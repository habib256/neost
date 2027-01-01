"""Contrat des commandes de comparaison, sans ROM, disquette ni émulateur."""
import io
import unittest
from contextlib import redirect_stderr
from pathlib import Path
from shlex import split

import title_cmd as tc


# Chaque ligne décrit un appel indépendant. Les cas valides vérifient aussi
# la valeur transmise après normalisation, pour détecter les replis silencieux.
CASES = {
    "frames": (
        "--frames ''", "--frames 1,", "--frames ,2", "--frames 1,,3",
        "--frames 3.5", "--frames 0", "--frames=-1", "--frames 1,01",
        "--frames 100000000", ("--frames 99999999,1", "frames", [1, 99999999])),
    "windows": (
        "--window -1", "--step 0", "--step -2", "--jobs 0", "--jobs -1",
        "--frames 2,10 --window 1 --offset -3", "--offset 2147483647",
        "--window 2147483647", ("--window 0", "window", 0),
        ("--frames 2 --window 1 --offset -2", "offset", -2)),
    "keys": (
        "--key 5", "--key 5:", "--key :5", "--key 1:5:6", "--key 1:-1",
        "--key 2:256", "--key 100000001:57", "--key=-1:57",
        ("--key 1:57", "key", [(1, 57)]), ("--key 100000000:255", "key", [(100000000, 255)])),
    "holds": (
        "--key-hold -1", "--key-hold 0", "--key-hold 216001",
        "--key 5:1 --key 5:1", "--key 6:2 --key 5:2", "--key 5:2 --key 13:2",
        "--key 4:3 --key 16:3 --hatari-delay-from 16 --hatari-delay -5",
        ("--key-hold 216000", "key_hold", 216000),
        ("--key 5:1 --key 5:2", "key", [(5, 1), (5, 2)]),
        ("--key 5:2 --key 14:2", "key", [(5, 2), (14, 2)])),
    "joy": (
        "--joy ''", "--joy 1", "--joy 2:", "--joy :x", "--joy abc:x",
        "--joy=-2:x", "--joy 100000001:x", "--joy 4:x --joy 6:y",
        ("--joy 0:x", "joy", (0, Path("x").resolve())),
        ("--joy '17:a b:c'", "joy", (17, Path("a b:c").resolve()))),
    "swap": (
        "--swap 1", "--swap 2:", "--swap :a", "--swap 2.5:a", "--swap=-2:a",
        "--swap 100000001:a", "--swap 3:a --swap 3:b",
        "--swap 3:a --swap 8:b --hatari-delay -5 --hatari-delay-from 8",
        ("--swap '1:a b:c'", "swap", [(1, Path("a b:c"))]),
        ("--swap 4:a --swap 5:b", "swap", [(4, Path("a")), (5, Path("b"))])),
    "mouse": (
        "--mouse 0:1", "--mouse 1:", "--mouse 1:Z", "--mouse 100000001:1",
        "--mouse 2:3 --mouse 3:L", "--mouse 6:1 --mouse 2:ll --hatari-delay -2 --hatari-delay-from 6",
        "--mouse-step 0", "--mouse-step 128", ("--mouse-step 127", "mouse_step", 127),
        ("--mouse 1:3 --mouse 3:r", "mouse", [(1, "3"), (3, "r")])),
    "delay": (
        "--hatari-delay-from -1", "--key 3:57 --hatari-delay -3", "--mouse 5:r --hatari-delay -6",
        "--swap 4:a --hatari-delay -4", "--joy 3:f --hatari-delay -4",
        "--key 1:1 --hatari-delay 2147483640", "--mouse 1:1 --hatari-delay 2147483646",
        "--swap 1:a --hatari-delay 2147483647",
        ("--joy 3:f --hatari-delay -3", "hatari_delay", -3),
        ("--key 1:3 --hatari-delay-from 2 --hatari-delay -5", "key", [(1, 3)])),
    "media": (
        "dir/d.st", "d.st", "--mem 3", "--mem 0m", "--mem 1.5m",
        "--fdc-seed -1", "--hatari-seed 4294967296",
        ("--mem 0", "mem", "512k"), ("--mem 2M", "mem", "2m"),
        ("--fdc-seed 0xffffffff", "fdc_seed", 4294967295)),
    "events": (
        (".", []), ("1", [(5, "leftdown"), (6, "leftup")]),
        ("2", [(5, "rightdown"), (6, "rightup")]),
        ("3", [(5, "leftdown"), (5, "rightdown"), (6, "leftup"), (6, "rightup")]),
        ("r", [(5, "leftdown"), (5, "mousemove 8 0"), (6, "leftup")]),
        ("l", [(5, "leftdown"), (5, "mousemove -8 0"), (6, "leftup")]),
        ("u", [(5, "leftdown"), (5, "mousemove 0 -8"), (6, "leftup")]),
        ("d", [(5, "leftdown"), (5, "mousemove 0 8"), (6, "leftup")]),
        ("12", [(5, "leftdown"), (6, "leftup"), (6, "rightdown"), (7, "rightup")]),
        ("UD", [(5, "mousemove 0 -8"), (6, "mousemove 0 8")])),
}


class TitleCases(unittest.TestCase):
    def check_case(self, group, case):
        if group == "events":
            script, expected = case
            self.assertEqual(tc.mouse_events([(5, script)]), expected)
        elif isinstance(case, tuple):
            command, field, expected = case
            self.assertEqual(getattr(tc.parse(["out", "d.st", *split(command)]), field), expected)
        else:
            with redirect_stderr(io.StringIO()) as errors, self.assertRaises(SystemExit) as result:
                tc.parse(["out", "d.st", *split(case)])
            self.assertEqual(result.exception.code, 2)
            self.assertIn("error:", errors.getvalue())


for group, cases in CASES.items():
    for index, case in enumerate(cases, 1):
        def test(self, g=group, c=case):
            with self.subTest(case=c):
                self.check_case(g, c)

        setattr(TitleCases, f"test_{group}_{index:02}", test)

if __name__ == "__main__":
    unittest.main()
