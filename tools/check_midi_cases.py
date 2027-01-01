"""100 contrôles du comparateur MIDI sur des impulsions synthétiques."""
import io
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

import midi_compare as midi


ON = bytes.fromhex("90 3c 40")
OFF = bytes.fromhex("80 3c 00")
PULSE = [(0, ON), (.5, OFF)]


def pedal(value, channel=0):
    return bytes([0xB0 + channel, 64, value])


class MidiCases(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.log = Path(tmp.name) / "dump.txt"
        self.src = Path(tmp.name) / "ref.mid"

    def record(self, events):
        self.log.write_text("# cpu_hz=1000000\n" + "".join(
            f"{round(t * 1000000)} {b:02X}\n" for t, msg in events for b in msg))

    def verdict(self, expected, actual, reference=PULSE, limit=0, **options):
        midi.to_smf(reference, self.src)
        self.record(actual)
        settings = dict(tol_ms=5, min_notes=1, max_notes=limit, dur_tol_ms=12)
        settings.update(options)
        with redirect_stdout(io.StringIO()) as output:
            result = midi.compare(self.log, self.src, **settings)
        self.assertEqual(result, expected, output.getvalue())

    def clock(self, header, expected):
        self.log.write_text(header + "\n100 F8\n")
        if expected is None:
            with self.assertRaises(ValueError):
                midi.read_log(self.log)
        else:
            self.assertEqual(midi.read_log(self.log), [(100 / expected, b"\xf8")])

    def row(self, line):
        self.log.write_text(line + "\n")
        with self.assertRaises(ValueError):
            midi.read_log(self.log)

    def option(self, options):
        with self.assertRaises(ValueError):
            self.verdict(0, PULSE, **options)

    def wire(self, raw, expected):
        self.record([(i / 1000, bytes([b])) for i, b in enumerate(bytes.fromhex(raw))])
        self.assertEqual(midi.read_log(self.log), [(t / 1000, bytes.fromhex(m)) for t, m in expected])

    def vlq(self, value, data):
        raw = bytes.fromhex(data)
        if value is None:
            with self.assertRaises(ValueError):
                midi.rd_vlq(raw, 0)
        else:
            self.assertEqual(midi.wr_vlq(value), raw)
            self.assertEqual(midi.rd_vlq(b"x" + raw + b"y", 1), (value, len(raw) + 1))

    def track(self, raw):
        with self.assertRaises(ValueError):
            list(midi.smf_track_events(bytes.fromhex(raw)))

    def tempo(self, gap, expected):
        reference = PULSE + [(1, ON), (1.5, OFF)]
        for origin in (0, 100):
            actual = [(origin + t, msg) for t, msg in PULSE + [(gap, ON), (gap + .5, OFF)]]
            self.verdict(expected, actual, reference)

    def duration(self, start, length, expected):
        self.verdict(expected, [(start, ON), (start + length, OFF)])

    def prefix(self, end, tail, expected):
        self.verdict(expected, [(0, ON), (end, bytes.fromhex(tail))], limit=1)

    def sustain(self, wanted, got, expected):
        def events(values):
            return [(0, ON)] + [(.05 * i, pedal(v, ch)) for i, (ch, v) in enumerate(values, 1)] + [(.5, OFF)]
        self.verdict(expected, events(got), events(wanted))


CASES = {
    "clock": [
        ("# cpu_hz=", None), ("# cpu_hz=abc", None), ("# cpu_hz=1.5", None),
        ("# cpu_hz=100Hz", None), ("# cpu_hz=0", None), ("# cpu_hz=-1", None),
        ("# cpu_hz=100 cpu_hz=200", None), ("# cpu_hz=100\n# cpu_hz=200", None),
        ("# other_cpu_hz=4", midi.CPU_HZ), ("# NeoST MIDI OUT dump — cpu_hz=1000 — test", 1000)],
    "row": [(s,) for s in ("-1 F8", "1_0 F8", "+1 F8", "1 0xF8", "1 +1", "1 0FF",
                            "1 100", "1 F8 extra", "2 F8\n1 F8", "1 F8\n# cpu_hz=1000")],
    "option": [(o,) for o in (
        {"min_notes": 0}, {"min_notes": -1}, {"max_notes": -1}, {"min_notes": 2, "max_notes": 1},
        {"tol_ms": -1}, {"tol_ms": float("nan")}, {"tol_ms": float("inf")},
        {"dur_tol_ms": -1}, {"dur_tol_ms": float("nan")}, {"dur_tol_ms": float("inf")})],
    "wire": [
        ("90 3c f8 40", [(0, "90 3c 40"), (2, "f8")]),
        ("f0 7d fa 01 f7", [(0, "f0 7d 01 f7"), (2, "fa")]),
        ("c1 02 03", [(0, "c1 02"), (2, "c1 03")]),
        ("d0 01 fe 02", [(0, "d0 01"), (2, "fe"), (3, "d0 02")]),
        ("f2 01 02 03", [(0, "f2 01 02")]), ("f0 7d f6", [(2, "f6")]),
        ("90 3c 80 3c 00", [(2, "80 3c 00")]), ("f1 00 01", [(0, "f1 00")]),
        ("c0 01 f3 00 02", [(0, "c0 01"), (2, "f3 00")]), ("f0 7d 01", [])],
    "vlq": [(0, "00"), (127, "7f"), (128, "81 00"), (16383, "ff 7f"),
            (16384, "81 80 00"), (2097152, "81 80 80 00"), (268435455, "ff ff ff 7f"),
            (None, ""), (None, "80"), (None, "81 80 80 80 00")],
    "track": [(s,) for s in ("00", "00 ff", "00 90 40", "00 80 ff 00", "00 40 00",
                              "00 ff 51 03 00 00 00", "00 ff 2f 01 01", "00 ff 2f 00 01",
                              "00 ff 80 00 00 ff 2f 00", "00 f0 04 01 f7")],
    "tempo": [(.98, 1), (.994999, 1), (.995, 0), (.995001, 0), (1, 0),
              (1.004999, 0), (1.005, 0), (1.005001, 1), (1.01, 1), (2, 1)],
    "duration": [(0, .486999, 1), (0, .487, 0), (0, .487001, 0), (0, .5, 0),
                 (0, .512999, 0), (0, .513, 0), (0, .513001, 1),
                 (100, .487, 0), (100, .513, 0), (100, .513001, 1)],
    "prefix": [(.1, "f8", 0), (.513, "f8", 0), (.513001, "f8", 1),
               (.6, "80", 1), (.6, "80 3c", 1), (.6, "f0 7d", 1), (.6, "f2 01", 1),
               (.3, "80 3c", 0), (.5, "80 3c 00", 0), (.6, "80 3c 00", 1)],
    "sustain": [
        ([], [(0, 0)], 0), ([(0, 63)], [], 0), ([(0, 64)], [(0, 127)], 0),
        ([(0, 64)], [(0, 63)], 1), ([(0, 127)], [(1, 127)], 1),
        ([(0, 127)], [(0, 64), (0, 65)], 0), ([(0, 127), (0, 0)], [(0, 127)], 1),
        ([(1, 64), (0, 64)], [(0, 64), (1, 64)], 1),
        ([(0, 64), (1, 64)], [(0, 64), (1, 64), (0, 127)], 0),
        ([(0, 64), (0, 0), (0, 0)], [(0, 127), (0, 63)], 0)],
}


for group, cases in CASES.items():
    for index, case in enumerate(cases, 1):
        def test(self, g=group, c=case):
            with self.subTest(case=c):
                getattr(self, g)(*c)

        setattr(MidiCases, f"test_{group}_{index:02}", test)

if __name__ == "__main__":
    unittest.main()
