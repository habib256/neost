"""100 cas adversariaux pour les verdicts de rejeu, sans émulateur ni média privé."""
import contextlib
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import run_game_replay as replay


class ReplayCases(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.case = dict(id="test", disk="game.st", rom="tos.img", machine="st", mem=1,
                         frames=[10], max_diff=.5)
        self.row = dict(disk="game.st", frames={"10": {"diff": .5}},
                        neost_halted=False, hatari_halted=False)

    def test_structure(self):
        # 20 cas : objets, trames et indicateurs d'arrêt.
        rows = [None, [], "bad", 1, {}]
        rows += [dict(self.row, frames=value) for value in (None, [], "10", 0, {})]
        rows += [dict(self.row, frames={"10": value}) for value in (None, [], "bad", 1, {})]
        rows += [dict(self.row, neost_halted=value) for value in (0, "", None)]
        rows += [dict(self.row, hatari_halted=True), dict(self.row, error="timeout")]
        for row in rows:
            with self.subTest(row=row):
                self.assertEqual(replay.assess(self.case, row)[0], 1)

    def test_percentages(self):
        # 20 cas : le seuil et la différence sont tous deux des pourcentages.
        for value in (None, "0", False, -1, 101, float("nan"), float("inf"), 0, .5, 100):
            for threshold in (True, False):
                with self.subTest(value=value, threshold=threshold):
                    case = dict(self.case, max_diff=value if threshold else 100)
                    row = dict(self.row, frames={"10": {"diff": 0 if threshold else value}})
                    valid = type(value) in (float, int) and 0 <= value <= 100
                    self.assertEqual(replay.assess(case, row)[0], 0 if valid else 1)

    def test_frames(self):
        # 15 cas : une clé JSON doit correspondre à une seule trame demandée.
        for frames in (None, [], "1", {}, 10, [False], [True], [0], [-1], [1.5], ["10"],
                       [10, 10], [10, "10"], [None], [10]):
            with self.subTest(frames=frames):
                keys = frames if isinstance(frames, list) else [1]
                row = dict(self.row, frames={str(k): {"diff": .1} for k in keys})
                self.assertEqual(replay.assess(dict(self.case, frames=frames), row)[0],
                                 0 if frames == [10] else 1)

    def test_checkpoints(self):
        # 15 cas : l'absence de preuve ne doit jamais valoir accord.
        digest = "a" * 64
        for expected in [None, "", 0, False, [], {}, "a" * 63, "a" * 65, "z" * 64, digest]:
            with self.subTest(expected=expected):
                row = dict(self.row, frames={"10": {"diff": 0, "neost_rgb_sha256": expected}})
                case = dict(self.case, scene_hashes={"10": expected})
                self.assertEqual(replay.assess(case, row)[0], 0 if expected == digest else 1)
        for checkpoints in (None, [], "bad", {"10": digest}, {"11": None}):
            with self.subTest(checkpoints=checkpoints):
                self.assertEqual(replay.assess(dict(self.case, scene_hashes=checkpoints), self.row)[0], 1)

    def test_summary(self):
        # 15 cas : le comparateur rend un seul résultat pour le disque demandé.
        out = self.root / "out"
        out.mkdir()
        summary = out / "summary.json"
        rows = [[], {}, None, [None], [self.row, self.row], [dict(self.row, disk="other.st")],
                [dict(self.row, frames={"10": {"diff": 0}, "11": {"diff": 0}})], [self.row]]
        for content in [json.dumps(r) for r in rows] + ["", "[", "null!", None]:
            with self.subTest(content=content):
                def write(cmd, **kwargs):
                    if content is not None:
                        summary.write_text(content)
                    return subprocess.CompletedProcess(cmd, 0, "", "")
                summary.write_text(json.dumps([self.row]))
                with patch.object(replay.subprocess, "run", side_effect=write):
                    self.assertEqual(replay.play(self.case, self.root)[0],
                                     0 if content == json.dumps([self.row]) else 1)
        for status in (1, 77, 124):
            with self.subTest(status=status), patch.object(replay.subprocess, "run",
                    return_value=subprocess.CompletedProcess([], status, "", "error")):
                self.assertEqual(replay.play(self.case, self.root)[0], 77 if status == 77 else 1)

    def test_manifest(self):
        # 15 cas : les erreurs de sélection précèdent tout lancement de jeu.
        manifest = self.root / "cases.json"
        for name in ("game.st", "tos.img"):
            (self.root / name).touch()
        documents = [None, [], {}, {"replays": None}, {"replays": "test"}, {"replays": [None]}]
        documents += [{"replays": [dict(self.case, id=value)]} for value in (None, 1, "", " ", "a,b")]
        documents += [{"replays": [dict(self.case, diagnostic=value)]} for value in ("false", 1, [])]
        documents.append({"replays": [self.case, self.case]})
        for document in documents:
            manifest.write_text(json.dumps(document))
            with self.subTest(document=document), patch.object(replay, "ROOT", self.root), \
                    patch.object(sys, "argv", ["replay", "--manifest", str(manifest)]), \
                    patch.object(replay, "play", return_value=(0, [])) as play, \
                    contextlib.redirect_stderr(io.StringIO()), contextlib.redirect_stdout(io.StringIO()):
                with self.assertRaises(SystemExit) as exc:
                    replay.main()
                self.assertEqual(exc.exception.code, 2)
                play.assert_not_called()


if __name__ == "__main__":
    unittest.main()
