#!/usr/bin/env python3
# Garde-fous du témoin pixel et des entrées datées, sans disque ni ROM.
# (c) 2026 VERHILLE Arnaud — projet NeoST.
import argparse
import hashlib
import io
import json
import shutil
import struct
import subprocess
import unittest
import wave
import zlib
from contextlib import redirect_stdout
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import patch

from compare_titles import Image, mouse_events, parse_mouse, pixel_difference, read_neost_frames
import compare_titles
import compare_sound
import compare_screenshot
from check_screenshot_cases import ScreenshotCases
from check_sound_cases import SoundCases
from check_title_cases import TitleCases
from check_midi_cases import MidiCases
from check_ppm_nonuniform import parse_p6
import midi_compare
import midi_simplify
import run_etalons
import run_game_replay
import run_disk_campaign as campaign
import run_video_sequences as video
import run_steem


class MeasurementCases(unittest.TestCase):
    def setUp(self):
        work = TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.work = Path(work.name)

    def test_campaign_duplicate_contents_and_indices(self):
        for name, value in [("A.st", b"a"), ("B.msa", b"a"), ("C-D2.st", b"b"),
                            ("D (Disk 2 of 2).ST", b"c"), ("E 2.stx", b"d")]:
            (self.work / name).write_bytes(value)
        self.assertEqual([p.name for p, _ in campaign.discover([self.work])], ["A.st", "E 2.stx"])

    def test_campaign_distinguishes_alerts_and_missing_runs(self):
        frame = dict(key="sample", diff=6, neost_rgb_sha256="same")
        Image.new("RGB", (20, 20)).save(self.work / "sample_n.png")
        row = dict(frames={str(i): frame for i in range(4)}, crash_frames=[3])
        self.assertEqual(campaign.classify(row, self.work), [
            "TOS crash marker", "Static samples", "Dark final screen", "Image difference > 5%"])
        frame.update(neost_rgb_sha256=campaign.DESKTOP["st"])
        self.assertIn("GEM desktop", campaign.classify(dict(row, machine="st"), self.work))
        self.assertNotIn("GEM desktop", campaign.classify(dict(row, machine="ste"), self.work))
        self.assertEqual(campaign.classify(dict(error="timeout", neost_halted=True, hatari_halted=True),
                                           self.work), ["NeoST CPU halted", "Hatari CPU halted", "Incomplete"])

    def test_campaign_reference_is_machine_and_rom_specific(self):
        old = dict(machine="ste", disk="a", sha256="d", rom="R", media_sha256={"roms/R": "h"},
                   frames={"300": dict(neost_rgb_sha256="v")}, alerts=[])
        self.assertFalse(campaign.regressions([old], [old]))
        for changes in (dict(machine="st"), dict(media_sha256={"roms/R": "x"}), dict(frames={}),
                        dict(frames={"300": dict(neost_rgb_sha256="x")}), dict(alerts=["TOS crash marker"])):
            self.assertTrue(campaign.regressions([dict(old, **changes)], [old]))

    def test_video_detects_single_bad_frame_and_missing_frame(self):
        def sample(x, color):
            im = Image.new("RGB", (32, 32))
            im.putpixel((x, 15), color)
            return video.signature(im)
        original = sample(10, (255, 0, 0))
        scene = dict(disk="A", rom="R", size=[32, 32], frames={"1": original, "2": original})
        for change, fields in [(sample(11, (255, 0, 0)), "rgb"), (sample(0, (255, 0, 0)), "borders+rgb"),
                               (sample(10, (0, 255, 0)), "palette+rgb"),
                               (sample(10, (0, 0, 0)), "dark+palette+rgb")]:
            altered = dict(scene, frames={"1": original, "2": change})
            self.assertEqual(list(video.differences(scene, altered)), ["2/"+fields])
        self.assertTrue(list(video.differences(scene, dict(scene, frames={"1": original}))))

    def test_steem_rejects_wrong_palette_and_blank(self):
        a, b = self.work / "a.ppm", self.work / "b.ppm"
        im = Image.new("RGB", (256, 96))
        im.save(b)
        with self.assertRaises(ValueError):
            run_steem.signature(b)
        for i in range(1, 16):
            im.paste((17*i, 0, 0), (16*i, 0, 16*i+16, 96))
        im.save(a)
        im.resize((512, 192), Image.Resampling.NEAREST).save(b)
        with redirect_stdout(io.StringIO()):
            run_steem.compare(a, b)
            im.paste((0, 255, 0), (16, 0, 32, 96))
            im.save(b)
            with self.assertRaises(ValueError):
                run_steem.compare(a, b)

    def test_completely_different_frame_still_matches_a_vbl(self):
        args = SimpleNamespace(offset=0, window=0, step=1)
        Image.new("RGB", (1, 1), "white").save(self.work / "000001.png")
        diff, _, vbl = compare_titles.best_match(self.work, 1, args, Image.new("RGB", (1, 1)))
        self.assertEqual((diff, vbl), (100, 1))

    def test_single_pixel_exceeds_zero_tolerance(self):
        args = SimpleNamespace(offset=0, window=0, step=1)
        ref = Image.new("RGB", (200, 200))
        img = ref.copy()
        img.putpixel((0, 0), (0, 0, 1))
        img.save(self.work / "000001.png")
        diff, _, _ = compare_titles.best_match(self.work, 1, args, ref)
        self.assertEqual(diff, 100 / 40000)

    def test_vblank_rows_do_not_count_when_blanked(self):
        args = SimpleNamespace(offset=0, window=0, step=1)
        ref = Image.new("RGB", (416, 276), (10, 20, 30))
        other = ref.copy()
        ref.paste((0, 0, 0), (0, 274, 416, 276))
        other.save(self.work / "000001.png")
        self.assertEqual(compare_titles.best_match(self.work, 1, args, ref)[0], 0)
        # Un dessin dans ces lignes, ou une rangée 273 noire, reste un écart.
        other.putpixel((5, 275), (0, 0, 9))
        other.save(self.work / "000001.png")
        self.assertGreater(compare_titles.best_match(self.work, 1, args, ref)[0], 0)
        Image.new("RGB", (416, 276), (10, 20, 30)).save(self.work / "000001.png")
        ref.paste((0, 0, 0), (0, 273, 416, 274))
        self.assertEqual(compare_titles.best_match(self.work, 1, args, ref)[0], 100 / 276)

    def test_replay_pal_snapshot_dimensions(self):
        # Les neuf lignes supérieures appartiennent aux nouvelles références.
        # La première et la dernière ligne graphique restent comparées dans les deux cas.
        frame = Image.new("RGB", (416, 285), "green")
        frame.paste("red", (0, 0, 416, 9))
        shot = self.work / "native.ppm"
        for height in (276, 285):
            expected = frame.crop((0, 285 - height, 416, 285))
            spec = dict(args=["tos.img"], size=[416, height], media_sha256={},
                        rgb_sha256=hashlib.sha256(expected.tobytes()).hexdigest())
            for y in (None, 0, 8, 9, 284):
                def capture(cmd, **kwargs):
                    self.assertIn("--no-disk", cmd)
                    image = frame.copy()
                    if y is not None:
                        image.putpixel((0, y), (0, 0, 255))
                    image.save(shot)
                    return SimpleNamespace(returncode=0, stdout="", stderr="")

                with self.subTest(height=height, y=y), patch.object(run_game_replay.subprocess, "run",
                                                                  side_effect=capture):
                    code, notes = run_game_replay.play_snapshot(spec, self.work)
                    self.assertEqual(code, int(height != 285 or y is not None))
                    if height == 276:
                        state = "matches" if y is None or y < 9 else "differs"
                        self.assertIn("historical PAL area " + state, notes[0])

    def test_replay_requires_measurable_frames(self):
        for frames, metrics, limit in (([], {}, 0), ([1], {"1": {"diff": float("nan")}}, 0),
                                       ([1], {"1": {"diff": 100}}, float("nan"))):
            with self.subTest(frames=frames, metrics=metrics, limit=limit):
                code, _ = run_game_replay.assess({"frames": frames, "max_diff": limit}, {"frames": metrics})
                self.assertEqual(code, 1)

    def run_manifest(self, entries, *args, **play_options):
        manifest = self.work / "manifest.json"
        manifest.write_text(json.dumps({"replays": entries}))
        argv = ["run_game_replay.py", "--manifest", str(manifest), *args]
        with patch.object(run_game_replay, "ROOT", self.work), patch.object(run_game_replay.sys, "argv", argv), \
                patch.object(run_game_replay, "report_cases"), \
                patch.object(run_game_replay, "play", **play_options) as play:
            return run_game_replay.main(), play.call_count

    def test_replay_selection_and_dependencies(self):
        disk = self.work / "disk"
        disk.touch()
        game = dict(id="game", disk="disk", rom="disk")
        for entries, args in (([game], ["--only", ""]), ([game, game], [])):
            with self.subTest(entries=entries, args=args):
                with self.assertRaises(SystemExit) as exc:
                    self.run_manifest(entries, *args, return_value=(0, []))
                self.assertEqual(exc.exception.code, 2)
        for missing in (dict(disk_b="absent"), dict(swaps=[[100, "absent"]])):
            with self.subTest(missing=missing):
                self.assertEqual(self.run_manifest([dict(game, **missing)], return_value=(0, [])), (77, 0))

    def test_timeout_preserves_other_replay_results(self):
        (self.work / "disk").touch()
        game = dict(id="slow", disk="disk", rom="disk")
        outcomes = [subprocess.TimeoutExpired(["compare_titles.py"], 1800), (0, [])]
        self.assertEqual(self.run_manifest([game, dict(game, id="next")], side_effect=outcomes), (1, 2))

    def test_ppm_rejects_multiple_captures(self):
        ppm = b"P6\n1 1\n255\n\x0a\x20\x0d"
        self.assertEqual(parse_p6(ppm), (1, 1, bytes([10, 32, 13])))
        self.assertEqual(parse_p6(ppm.replace(b"255\n", b"255\r\n")), (1, 1, bytes([10, 32, 13])))
        with self.assertRaises(ValueError):
            parse_p6(ppm + ppm)

    def test_png_rejects_incomplete_capture(self):
        def chunk(kind, body):
            return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))

        name = self.work / "frame.png"
        header = chunk(b"IHDR", struct.pack(">IIBBBBB", 1, 1, 8, 2, 0, 0, 0))
        data = b"\x89PNG\r\n\x1a\n" + header + chunk(b"IDAT", zlib.compress(bytes(4)))
        end = chunk(b"IEND", b"")
        name.write_bytes(data + end)
        self.assertEqual(compare_screenshot._load_image(name), (1, 1, bytes(3)))
        for broken in (data, data + end[:-1], data + end[:-1] + bytes([end[-1] ^ 1])):
            with self.subTest(length=len(broken)), patch.object(compare_screenshot.subprocess, "run") as ffmpeg:
                name.write_bytes(broken)
                with self.assertRaises(ValueError):
                    compare_screenshot._load_image(name)
                ffmpeg.assert_not_called()

    def test_full_keeps_native_pixels_for_equal_dimensions(self):
        w, h = 2 * compare_screenshot.BUFFER[2], 2 * compare_screenshot.BUFFER[3]
        a, b = self.work / "a.ppm", self.work / "b.ppm"
        header = f"P6\n{w} {h}\n255\n".encode()
        a.write_bytes(header + bytes(w * h * 3))
        b.write_bytes(header + b"\x01" + bytes(w * h * 3 - 1))
        diff, total, _ = compare_screenshot.compare(a, b, "full")
        self.assertEqual((diff, total), (1, w * h))
        b.write_bytes(f"P6\n{w // 2} {h // 2}\n255\n".encode() + bytes(w * h * 3 // 4))
        diff, total, _ = compare_screenshot.compare(a, b, "full")
        self.assertEqual((diff, total), (0, w * h // 4))

    def test_midi_system_status_cancels_running_status(self):
        log = self.work / "midi.log"
        sequence = bytes.fromhex("90 3c 40 3d f8 40 f0 7d f7 3e 40 f1 00 01 90 40 40")
        log.write_text("".join(f"{i} {byte:02x}\n" for i, byte in enumerate(sequence)))
        messages = [m for _, m in midi_compare.read_log(log)]
        notes, _ = midi_compare.notes_of(midi_compare.read_log(log))
        self.assertEqual([note[2] for note in notes], [60, 61, 64])
        self.assertIn(b"\xf8", messages)
        self.assertEqual([m for m in messages if m[0] == 0xF1], [b"\xf1\x00"])
        exported = self.work / "export.mid"
        midi_compare.to_smf(midi_compare.read_log(log), exported)
        notes, _ = midi_compare.notes_of(midi_compare.read_smf(exported))
        self.assertEqual([note[2] for note in notes], [60, 61, 64])

    def test_midi_invalid_clock_or_decreasing_timestamp(self):
        log = self.work / "midi.log"
        for text in ("# cpu_hz=0\n0 90\n", "20 90\n10 3c\n20 40\n"):
            with self.subTest(text=text):
                log.write_text(text)
                with self.assertRaises(ValueError):
                    midi_compare.read_log(log)

    @staticmethod
    def smf(*tracks, fmt=0, count=None):
        header = b"MThd" + struct.pack(">IHHH", 6, fmt, len(tracks) if count is None else count, 96)
        return header + b"".join(b"MTrk" + struct.pack(">I", len(track)) + track for track in tracks)

    def test_simplifier_skips_unknown_chunks(self):
        song = self.smf(bytes.fromhex("00 90 3c 40 00 ff 2f 00"))
        extended = song[:14] + b"Xtra" + (2).to_bytes(4, "big") + b"ok" + song[14:]
        self.assertEqual(midi_simplify.parse(extended), midi_simplify.parse(song))

    def test_simplifier_rejects_independent_sequences(self):
        end = bytes.fromhex("00 ff 2f 00")
        with self.assertRaises(ValueError):
            midi_simplify.parse(self.smf(end, end, fmt=2))

    def test_simplifier_keeps_trailing_rest(self):
        song = self.smf(bytes.fromhex("00 90 3c 40 30 80 3c 20 18 ff 2f 00"))
        for build in (midi_simplify.build, midi_simplify.build_per_channel):
            converted = build(*midi_simplify.parse(song), 96)
            self.assertIn(bytes.fromhex("18 ff 2f 00"), converted)

    def test_simplifier_keeps_default_tempo_before_first_change(self):
        song = self.smf(bytes.fromhex("00 90 3c 40 60 ff 51 03 03 0d 40 60 80 3c 20 00 ff 2f 00"))
        path = self.work / "tempo.mid"
        path.write_bytes(song)
        expected = midi_compare.read_smf(path)
        for build in (midi_simplify.build, midi_simplify.build_per_channel):
            path.write_bytes(build(*midi_simplify.parse(song), 96))
            self.assertEqual(midi_compare.read_smf(path), expected)

    def test_detach_keeps_short_note_playable(self):
        events = [(0, 0, bytes.fromhex("90 3c 40")), (0, 1, bytes.fromhex("80 3c 20"))]
        self.assertEqual([ev[2] for ev in midi_simplify.detach_repeats(events)], [ev[2] for ev in events])

    def test_detach_unison_keeps_final_release_velocity(self):
        events = [(t, i, bytes.fromhex(msg)) for i, (t, msg) in enumerate(
            [(0, "90 3c 40"), (0, "90 3c 50"), (3, "80 3c 10"), (6, "80 3c 60")])]
        self.assertEqual(midi_simplify.detach_repeats(events)[-1][2], events[-1][2])

    def test_simplifier_names_fit_gemdos(self):
        taken = set()
        for stem in ("Étude", "歌曲", "Etude"):
            name = midi_simplify.short_name(stem, taken)
            self.assertRegex(name, r"^[A-Z0-9]{1,8}\.MID$")
        self.assertEqual(len(taken), 3)

    def simplify_cli(self, out, *options):
        return subprocess.run([compare_titles.sys.executable, midi_simplify.__file__,
                               str(self.work), str(out), *options], capture_output=True)

    def test_simplifier_refuses_source_directory_alias(self):
        source = self.work / "SONG.MID"
        original = self.smf(bytes.fromhex("00 ff 01 01 61 00 ff 2f 00"))
        source.write_bytes(original)
        alias = self.work / "alias"
        alias.symlink_to(self.work, target_is_directory=True)
        self.assertNotEqual(self.simplify_cli(alias).returncode, 0)
        self.assertEqual(source.read_bytes(), original)

    def test_simplifier_rejects_invalid_ppqn_before_batch(self):
        for value in ("0", "-1", "32768"):
            self.assertNotEqual(self.simplify_cli(self.work / "out", "--ppqn", value).returncode, 0)

    def test_simplifier_index_has_single_crlf(self):
        out = self.work / "out"
        self.assertEqual(self.simplify_cli(out).returncode, 0)
        index = (out / "NOMS.TXT").read_bytes()
        self.assertIn(b"\r\n", index)
        self.assertNotIn(b"\r\r", index)

    def test_smf_rejects_missing_or_truncated_tracks(self):
        song = self.work / "song.mid"
        track = bytes.fromhex("00 90 3C 40 30 80 3C 00 00 FF 2F 00")
        historical = bytes.fromhex("00 90 3C 40 00 FF 01 01 41 30 3C 00 00 FF 2F 00")
        song.write_bytes(self.smf(historical))
        self.assertEqual(midi_compare.read_smf(song)[-1], (.25, b"\x90\x3c\x00"))
        for data in (self.smf(track)[:-1], self.smf(track, fmt=1, count=2),
                     self.smf(bytes.fromhex("00 90 3C"))):
            with self.subTest(data=data.hex()):
                song.write_bytes(data)
                with self.assertRaises(ValueError):
                    midi_compare.read_smf(song)

    def test_smf_type_two_is_not_one_timeline(self):
        song = self.work / "song.mid"
        first = bytes.fromhex("00 90 3C 40 30 80 3C 00 00 FF 2F 00")
        second = bytes.fromhex("00 90 3E 40 30 80 3E 00 00 FF 2F 00")
        song.write_bytes(self.smf(first, second, fmt=1))
        self.assertEqual(len(midi_compare.read_smf(song)), 4)
        song.write_bytes(self.smf(first, second, fmt=2))
        with self.assertRaisesRegex(ValueError, "format"):
            midi_compare.read_smf(song)

    def test_midi_pedal_during_the_final_held_note(self):
        song, log = self.work / "song.mid", self.work / "midi.log"
        track = bytes.fromhex("00 90 3C 40 18 B0 40 7F 18 80 3C 00 00 FF 2F 00")
        song.write_bytes(self.smf(track))
        for pedal, expected in (([], 1), ([(125, "B0 40 7F")], 0)):
            with self.subTest(pedal=pedal), redirect_stdout(io.StringIO()):
                events = [(0, "90 3C 40"), *pedal, (250, "80 3C 00")]
                log.write_text("# cpu_hz=1000\n" + "".join(f"{t} {b}\n" for t, msg in events for b in msg.split()))
                self.assertEqual(midi_compare.compare(log, song, 5, 1, 0, 12), expected)

    @unittest.skipUnless(shutil.which("ffmpeg"), "ffmpeg unavailable")
    def test_audio_opposite_stereo_channels(self):
        path = self.work / "stereo.wav"
        with wave.open(str(path), "wb") as wav:
            wav.setparams((2, 2, compare_sound.RATE, 0, "NONE", ""))
            wav.writeframes(struct.pack("<hhhh", 1000, -1000, -1000, 1000) * (compare_sound.WINDOW // 2))
        self.assertAlmostEqual(compare_sound.envelope(path)[0], 1000, delta=1)

    @unittest.skipUnless(shutil.which("ffmpeg"), "ffmpeg unavailable")
    def test_audio_mono_gain_and_stereo_dc(self):
        for channels, frame, expected in ((1, (1000, -1000), 1000), (2, (500, -500, 500, -500), 0)):
            path = self.work / "control.wav"
            with wave.open(str(path), "wb") as wav:
                wav.setparams((channels, 2, compare_sound.RATE, 0, "NONE", ""))
                wav.writeframes(struct.pack("<" + "h" * len(frame), *frame) * (compare_sound.WINDOW // 2))
            self.assertAlmostEqual(compare_sound.envelope(path)[0], expected, delta=1)

    def test_audio_tied_periodic_shifts(self):
        repeated = [100, 200] * 50
        self.assertEqual(compare_sound.best_shift(repeated, repeated, 1)[1], 0)

    def test_audio_constant_fractional_envelope(self):
        self.assertIsNone(compare_sound.correlation([100.2] * 26, [100.2] * 26))

    def assert_sound_option_rejected(self, option, value):
        disk = self.work / "test.st"
        disk.touch()
        argv = ["compare_sound.py", str(self.work / "out"), str(disk), option, value]
        with patch.object(compare_sound.sys, "argv", argv), patch.object(compare_sound, "HATARI", disk), \
                patch.object(compare_sound, "HEADLESS", disk), patch.object(compare_sound.shutil, "which", return_value="ffmpeg"), \
                patch.object(compare_sound, "compare", return_value={"verdict": "ok"}) as capture, \
                self.assertRaises(SystemExit) as exc:
            compare_sound.main()
        self.assertEqual(exc.exception.code, 2)
        capture.assert_not_called()

    def test_audio_window_option(self):
        self.assert_sound_option_rejected("--window", "nan")

    def test_audio_correlation_option(self):
        self.assert_sound_option_rejected("--min-corr", "-1.2")

    def test_audio_jobs_option(self):
        self.assert_sound_option_rejected("--jobs", "0")

    def test_audio_frames_option(self):
        self.assert_sound_option_rejected("--frames", "0")

    def test_audio_missing_launch_disk(self):
        result = compare_sound.compare(self.work / "absent.st", SimpleNamespace(launch=True))
        self.assertEqual(result["verdict"], "error")

    def test_audio_same_name_different_disks(self):
        paths = []
        for directory in ("a", "b"):
            path = self.work / directory / "game.st"
            path.parent.mkdir()
            path.touch()
            paths.append(path)
        rows = [compare_sound.compare(p, SimpleNamespace(launch=True)) for p in paths]
        self.assertNotEqual(rows[0], rows[1])

    def test_audio_fifo_write_error(self):
        disk = self.work / "original.st"
        disk.touch()
        args = SimpleNamespace(rom="tos.img", machine="st", mem="1m", frames=100, auto=None)
        with patch.object(compare_sound.subprocess, "Popen") as start, \
                patch.object(compare_sound.os, "open", return_value=42), \
                patch.object(compare_sound.os, "write", side_effect=BrokenPipeError), \
                patch.object(compare_sound.os, "close") as close:
            proc = start.return_value
            proc.poll.return_value = None
            with self.assertRaises(BrokenPipeError):
                compare_sound.run_hatari(disk, args, self.work, self.work / "h.wav")
            close.assert_called_once_with(42)
            proc.wait.assert_called()

    def test_audio_halt_with_exit_zero_is_a_capture_error(self):
        path = self.work / "d.st"
        path.touch()
        args = SimpleNamespace(launch=False, auto=None, machine="st", rom="r", mem="1m", frames=50)
        def hatari(_disk, _args, _work, wav):
            wav.touch()
        with patch.object(compare_sound.subprocess, "run", return_value=subprocess.CompletedProcess(
                [], 0, stdout=b"", stderr=b"[headless] CPU halted")), \
             patch.object(compare_sound, "run_hatari", side_effect=hatari), \
             patch.object(compare_sound, "envelope", return_value=[0.0]):
            self.assertEqual(compare_sound.compare(path, args)["verdict"], "error")

    def test_audio_constant_active_envelope_has_no_correlation(self):
        path = self.work / "d.st"
        args = SimpleNamespace(launch=False, auto=None, window=12, min_corr=.7)
        def hatari(_disk, _args, _work, wav):
            wav.touch()
        with patch.object(compare_sound, "run_neost"), \
             patch.object(compare_sound, "run_hatari", side_effect=hatari), \
             patch.object(compare_sound, "envelope", return_value=[100.0] * 30):
            result = compare_sound.compare(path, args)
        self.assertEqual(result["verdict"], "inconclusive")
        self.assertNotIn("corr", result)


def check_sound_capture() -> None:
    with TemporaryDirectory() as tmp:
        disk = Path(tmp) / "source.st"
        disk.touch()
        args = SimpleNamespace(launch=False, auto=None, machine="st", rom="rom.img", mem="1m", frames=50)

        for status, envelopes, expected in (
            (9, ([0], [0]), "error"),   # Hatari a écrit le WAV avant de s'arrêter en erreur.
            (0, ([], [0]), "error"),
            (0, ([0], []), "error"),
            (0, ([0], [0]), "silent"),
        ):
            def start_hatari(*cmd, cwd, **kwargs):
                (cwd / "h.wav").touch()
                return SimpleNamespace(poll=lambda: status, wait=lambda timeout: status)

            with patch.object(compare_sound, "run_neost"), \
                 patch.object(compare_sound.subprocess, "Popen", side_effect=start_hatari), \
                 patch.object(compare_sound, "envelope", side_effect=envelopes):
                row = compare_sound.compare(disk, args)
            assert row["verdict"] == expected, (status, envelopes, row)

        argv = ["compare_sound.py", tmp, str(disk)]
        for verdict, expected in (("error", 1), ("diverge", 0)):
            with patch.object(compare_sound, "compare", return_value={"verdict": verdict}), \
                 patch.object(compare_sound, "HATARI", disk), patch.object(compare_sound, "HEADLESS", disk), \
                 patch.object(compare_sound.shutil, "which", return_value="ffmpeg"), \
                 patch.object(compare_sound.sys, "argv", argv):
                assert compare_sound.main() == expected, verdict


def check_midi_performance() -> None:
    with TemporaryDirectory() as tmp:
        song, log = Path(tmp) / "source.mid", Path(tmp) / "midi.log"
        # Piste à 96 ticks/noire : deux tempos au tick zéro, le dernier vaut 120 BPM.
        track = bytes.fromhex("00 FF 51 03 0F 42 40 00 FF 51 03 07 A1 20 "
                              "00 90 3C 40 30 80 3C 00 30 90 3E 40 30 80 3E 00 00 FF 2F 00")
        song.write_bytes(b"MThd" + struct.pack(">IHHH", 6, 0, 1, 96)
                         + b"MTrk" + struct.pack(">I", len(track)) + track)
        assert [t for t, _ in midi_compare.read_smf(song)] == [0, .25, .5, .75]

        on, off = (0, "90 3C 40"), (250, "80 3C 00")
        second = [(500, "90 3E 40"), (750, "80 3E 00")]
        for events, limit, expected in (
            ([on, off, *second], 0, 0),                  # morceau entier
            ([on, off], 2, 1),                           # seule la première des deux notes
            ([on, *second], 2, 1),                       # relâchement dû à 250 ms
            ([on, (500, "80 3C 00")], 1, 1),             # durée fausse sur une seule note
            ([on, (100, "F8")], 1, 0),                   # capture arrêtée avant le note-off
        ):
            log.write_text("# cpu_hz=1000\n" + "".join(f"{t} {b}\n" for t, msg in events for b in msg.split()))
            with redirect_stdout(io.StringIO()) as output:
                result = midi_compare.compare(log, song, 5, 1, limit, 12)
            assert result == expected, (events, output.getvalue())


def main() -> int:
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(MeasurementCases)
    suite.addTests(unittest.defaultTestLoader.loadTestsFromTestCase(ScreenshotCases))
    suite.addTests(unittest.defaultTestLoader.loadTestsFromTestCase(SoundCases))
    suite.addTests(unittest.defaultTestLoader.loadTestsFromTestCase(TitleCases))
    suite.addTests(unittest.defaultTestLoader.loadTestsFromTestCase(MidiCases))
    if not unittest.TextTestRunner().run(suite).wasSuccessful():
        return 1
    check_midi_performance()
    check_sound_capture()
    with TemporaryDirectory() as tmp:
        prefix = Path(tmp) / "n_"
        Image.new("RGB", (2, 1), "red").save(f"{prefix}00101.ppm")
        Image.new("RGB", (2, 1), "blue").save(f"{prefix}00200.ppm")
        # Une image voisine ne peut remplacer la capture finale manquante.
        try:
            read_neost_frames(prefix, [101, 201])
        except RuntimeError as exc:
            assert "201" in str(exc)
        else:
            raise AssertionError("Missing final capture replaced by an earlier image")
        Image.new("RGB", (2, 1), "green").save(f"{prefix}00201.ppm")
        frames = read_neost_frames(prefix, [101, 201])
        assert frames[101].getpixel((0, 0)) == (255, 0, 0)
        assert frames[201].getpixel((0, 0)) == (0, 128, 0)
        # Un instantané natif ne doit pas valider un halt avec la bonne image,
        # ni une autre scène. Médias factices ; aucun émulateur lancé ici.
        root = Path(tmp)
        (root / "disk.st").write_bytes(b"source")
        scene = Image.new("RGB", (2, 1), "green")
        shot = root / "native.ppm"
        scene.save(shot)
        spec = dict(args=["tos.img", "--disk", "disk.st", "--diskb", "disk.st",
                          "--disk-at", "12", "disk.st"], size=[2, 1],
                    media_sha256={"disk.st": hashlib.sha256(b"source").hexdigest()},
                    rgb_sha256=hashlib.sha256(scene.tobytes()).hexdigest())
        with patch.object(run_game_replay, "ROOT", root):
            # Une capture laissée par un passage précédent ne prouve rien.
            with patch.object(run_game_replay.subprocess, "run",
                              return_value=SimpleNamespace(returncode=0, stdout="", stderr="")):
                assert run_game_replay.play_snapshot(spec, root)[0] == 1
            for color, stderr, expected in (("green", "", 0), ("green", "CPU halted", 1), ("red", "", 1)):
                def capture(cmd, **kwargs):
                    for flag, offset in (("--disk", 1), ("--diskb", 1), ("--disk-at", 2)):
                        mounted = root / cmd[cmd.index(flag) + offset]
                        assert not mounted.samefile(root / "disk.st") and mounted.read_bytes() == b"source"
                    Image.new("RGB", (2, 1), color).save(shot)
                    return SimpleNamespace(returncode=0, stdout="", stderr=stderr)

                with patch.object(run_game_replay.subprocess, "run", side_effect=capture):
                    assert run_game_replay.play_snapshot(spec, root)[0] == expected
    # Une capture identique ne doit jamais valider une double faute masquée par exit 0.
    with TemporaryDirectory() as tmp:
        out = Path(tmp) / "capture.ppm"
        for message, expected in (("CPU halted", 1), ("normal completion", 0)):
            with patch.object(run_etalons, "headless_cmd", return_value=["headless"]), \
                 patch.object(run_etalons, "run_timed", return_value=SimpleNamespace(
                     returncode=0, stdout="", stderr=message)):
                assert run_etalons.run_headless_capture({}, out) == expected
        assert out.with_suffix(".log").read_text() == "normal completion"
    # Le démarrage du disque virtuel a besoin de variables système initialisées.
    # Garder le protocole natif sans patch pour une disquette ordinaire.
    with TemporaryDirectory() as tmp:
        root = Path(tmp); disk = root / "source.st"; disk.write_bytes(b"source")
        for gemdos, expected in ((None, "off"), (root, "on")):
            work = root / expected; work.mkdir()
            args = SimpleNamespace(frames=[10], offset=0, window=0, step=1,
                hatari_delay=0, hatari_delay_from=0, swap=[], machine="ste", rom=disk,
                mem="2m", gemdos=gemdos, disk_b=None, auto=None, hatari_trace=None,
                hatari_seed=1, joy=None, key=[], mouse=[])
            with patch.object(compare_titles.subprocess, "run", return_value=SimpleNamespace(
                    returncode=0, stdout="", stderr="", check_returncode=lambda: None)) as run:
                compare_titles.hatari_shots(disk, args, work)
                cmd = run.call_args.args[0]
                assert cmd[cmd.index("--patch-tos") + 1] == expected
                assert cmd[cmd.index("--fast-boot") + 1] == "off"

    black = Image.new("RGB", (2, 1))
    assert pixel_difference(black, black) == 0
    for color in ((1, 0, 0), (0, 1, 0), (0, 0, 1)):
        changed = black.copy()
        changed.putpixel((0, 0), color)
        assert pixel_difference(black, changed) == 50, color
    try:
        pixel_difference(black, Image.new("RGB", (1, 1)))
    except ValueError:
        pass
    else:
        raise AssertionError("Different capture dimensions accepted")

    # Clic tenu, ajout du second bouton, puis déplacement : les deux boutons
    # doivent se relâcher à la même trame, avant le mouvement relatif.
    assert mouse_events([(5, "113D.")], 60) == [
        (5, "leftdown"), (7, "rightdown"), (8, "leftup"),
        (8, "rightup"), (8, "mousemove 0 60"),
    ]
    assert mouse_events([(5, "2")]) == [(5, "rightdown"), (6, "rightup")]
    for text in ("0:D", "1:", "1:X", "1:D*5", "-1:1"):
        try:
            parse_mouse(text)
        except argparse.ArgumentTypeError:
            pass
        else:
            raise AssertionError(f"Invalid mouse script accepted: {text}")
    try:
        mouse_events([(1, "11"), (3, "D")])
    except ValueError:
        pass
    else:
        raise AssertionError("Final button release overlaps the next script")

    # 2026-11-12 : une passe dont les lignes sont en erreur ne rend pas 0, et une image
    # Hatari d'une passe précédente n'est pas reprise quand la fenêtre n'en a aucune.
    with TemporaryDirectory() as tmp:
        out = Path(tmp)
        disk = out / "d.st"
        disk.write_bytes(b"x")
        argv = ["compare_titles.py", str(out / "o"), str(disk), "--rom", str(disk)]
        with patch.object(compare_titles, "one",
                          return_value={"disk": "d.st", "frames": {}, "error": "boom"}), \
             patch.object(compare_titles.shutil, "which", return_value="/bin/true"), \
             patch.object(compare_titles, "HATARI", disk), patch.object(compare_titles, "HEADLESS", disk), \
             patch.object(compare_titles.sys, "argv", argv):
            assert compare_titles.main() == 1, "all rows failed but compare_titles returned 0"
        args = SimpleNamespace(fdc_seed=None, hatari_seed=1, key_hold=8, offset=0, window=1, step=1,
                               mouse=[], mouse_step=8, rom=str(disk), disk_b=None, swap=[], frames=[10])
        key = hashlib.md5(disk.name.encode()).hexdigest()[:8]
        stale = out / f"{key}_10_h.png"
        Image.new("RGB", (2, 1), "red").save(stale)
        hdir = out / "hshots"
        hdir.mkdir()
        (hdir / "x.png").write_bytes(b"")
        with patch.object(compare_titles, "neost_frames", return_value={10: Image.new("RGB", (2, 1))}), \
             patch.object(compare_titles, "hatari_shots", return_value=hdir), \
             patch.object(compare_titles, "best_match", return_value=(100.0, None, None)):
            row = compare_titles.one(disk, args, out)
        assert "error" in row, row
        assert not stale.exists(), "stale Hatari image from a previous pass kept"
    print("PIXEL AND INPUT COMPARISON CHECKS OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
