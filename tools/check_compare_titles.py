#!/usr/bin/env python3
# Garde-fous du témoin pixel et des entrées datées, sans disque ni ROM.
# (c) 2026 VERHILLE Arnaud — projet NeoST.
import argparse
import hashlib
import io
import struct
from contextlib import redirect_stdout
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import patch

from compare_titles import Image, mouse_events, parse_mouse, pixel_difference, read_neost_frames
import compare_titles
import compare_sound
import midi_compare
import run_etalons
import run_game_replay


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
        scene.save(root / "native.ppm")
        spec = dict(args=[], size=[2, 1],
                    media_sha256={"disk.st": hashlib.sha256(b"source").hexdigest()},
                    rgb_sha256=hashlib.sha256(scene.tobytes()).hexdigest())
        with patch.object(run_game_replay, "ROOT", root):
            for stderr, expected in (("", 0), ("CPU halted", 1)):
                with patch.object(run_game_replay.subprocess, "run",
                                  return_value=SimpleNamespace(returncode=0, stdout="", stderr=stderr)):
                    assert run_game_replay.play_snapshot(spec, root)[0] == expected
            Image.new("RGB", (2, 1), "red").save(root / "native.ppm")
            with patch.object(run_game_replay.subprocess, "run",
                              return_value=SimpleNamespace(returncode=0, stdout="", stderr="")):
                assert run_game_replay.play_snapshot(spec, root)[0] == 1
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
        assert "error" not in row, row
        assert not stale.exists(), "stale Hatari image from a previous pass kept"
    print("PIXEL AND INPUT COMPARISON CHECKS OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
