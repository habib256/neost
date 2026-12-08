#!/usr/bin/env python3
"""Régressions de lecture de l'export Atari Legend et de publication de l'index."""
import contextlib
import gzip
import io
import hashlib
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

import import_atari_legend as legend


class LegendCases(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.dump = self.root / "sample.sql.gz"
        self.disk = self.root / "GAME.ST"
        self.disk.write_bytes(b"fixture")
        self.digest = hashlib.sha512(self.disk.read_bytes()).hexdigest()

    def export(self, games="INSERT INTO `games` VALUES\n(1,'Titre');", fmt="st"):
        sql = (games + "\nINSERT INTO `media` VALUES\n(1,1,NULL,NULL);\n"
               "INSERT INTO `game_releases` VALUES\n(1,1,NULL);\n"
               "INSERT INTO `menu_disks` VALUES\n(1,NULL,NULL,1,NULL);\n"
               f"INSERT INTO `dumps` VALUES\n(1,1,'{fmt}','{self.digest}',7);\n")
        with gzip.open(self.dump, "wt", encoding="utf-8") as out:
            out.write(sql)
        return legend.read_export(self.dump)

    def test_inline_values(self):
        self.assertIn("1", self.export("INSERT INTO `games` VALUES (1,'Titre');")["games"])

    def test_two_rows_one_line(self):
        games = self.export("INSERT INTO `games` VALUES\n(1,'Un'),(2,'Deux');")["games"]
        self.assertEqual(games["2"][1], "Deux")

    def test_indented_tuple(self):
        self.assertIn("1", self.export("INSERT INTO `games` VALUES\n    (1,'Titre');")["games"])

    def test_unterminated_final_insert(self):
        self.export()
        with gzip.open(self.dump, "at") as out:
            out.write("INSERT INTO `games` VALUES\n(2,'Incomplet'),\n")
        with self.assertRaises(ValueError):
            legend.read_export(self.dump)

    def test_sql_whitespace_escapes(self):
        games = self.export("INSERT INTO `games` VALUES\n" + r"(1,'Un\nDeux\tTrois');")["games"]
        self.assertEqual(legend.label(games["1"][1]), "Un Deux Trois")

    def test_space_before_quoted_comma(self):
        games = self.export("INSERT INTO `games` VALUES\n(1, 'Un, deux');")["games"]
        self.assertEqual(games["1"][1], "Un, deux")

    def test_literal_null_title(self):
        tables = self.export("INSERT INTO `games` VALUES\n(1,'NULL');")
        self.assertEqual(legend.game_label(tables, "1"), ("NULL", "NULL"))

    def test_uppercase_dump_format(self):
        entries = legend.make_catalogue(self.export(fmt="ST"))
        self.assertIn(("st", 7, self.digest), entries)

    def test_zip_contains_second_mountable_disk(self):
        entries = legend.make_catalogue(self.export())
        archive = self.root / "set.zip"
        with zipfile.ZipFile(archive, "w") as out:
            out.write(self.disk, "GAME.ST")
            out.writestr("OTHER.CTR", b"fixture 2")
        self.assertIsNone(legend.recognise(archive, {("st", 7)}, entries))

    def test_archive_and_raw_image_agree(self):
        self.export("INSERT INTO `games` VALUES (1,'L''aventure (disque 1); suite');")
        archive = self.root / "game.zip"
        with zipfile.ZipFile(archive, "w") as out:
            out.write(self.disk, "lib/GAME.ST")
            out.writestr("__MACOSX/._GAME.ST", b"metadata")
        with patch.object(sys, "argv", ["import_atari_legend.py", str(self.dump), str(self.root)]), \
                contextlib.redirect_stdout(io.StringIO()):
            legend.main()
        rows = [line.split("\t") for line in (self.root / "atari-legend.tsv").read_text().splitlines()[1:]]
        self.assertEqual({row[0] for row in rows}, {"GAME.ST", "game.zip"})
        self.assertEqual({row[2] for row in rows}, {"L'aventure (disque 1); suite"})

    def test_failed_publication_cleans_temp(self):
        self.export()
        dest = self.root / "atari-legend.tsv"
        dest.write_text("ancien index")
        before = set(self.root.iterdir())
        with patch.object(sys, "argv", ["import_atari_legend.py", str(self.dump), str(self.root)]), \
                patch.object(Path, "replace", side_effect=OSError("test")), self.assertRaises(OSError):
            legend.main()
        self.assertEqual(dest.read_text(), "ancien index")
        self.assertEqual(set(self.root.iterdir()), before)


if __name__ == "__main__":
    unittest.main()
