#!/usr/bin/env python3
"""Exerce l'import DAT sur de petits catalogues temporaires."""
import contextlib
import io
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
import warnings
import zipfile

import import_floppy_dats as dat


class FloppyDatCases(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name)
        self.pack = root / "tosec.zip"
        self.source = root / "no-intro.dat"
        self.output = root / "index.tsv"
        self.sha = "a" * 40
        self.fields = f"size 12 crc 12345678 sha1 {self.sha}"
        self.member = "Atari ST - Games - [ST] test.dat"
        self.source.write_text(f'game ( rom ( name "Base.ipf" {self.fields} ) )')
        self.xml = f'<datafile><game><rom name="Base.st" size="12" crc="87654321" sha1="{self.sha}"/></game></datafile>'
        self.archive([(self.member, self.xml)])

    def archive(self, entries):
        with zipfile.ZipFile(self.pack, "w") as archive, warnings.catch_warnings():
            warnings.simplefilter("ignore", UserWarning)
            for name, xml in entries:
                archive.writestr(name, xml)

    def convert(self, *args):
        argv = ["import_floppy_dats.py", "--tosec", str(self.pack),
                "--no-intro", str(self.source), *map(str, args), str(self.output)]
        with patch.object(sys, "argv", argv), contextlib.redirect_stdout(io.StringIO()):
            dat.main()
        return self.output.read_text().splitlines()[1:]

    def test_multiline(self):
        self.source.write_text(f'rom ( name "Base.ipf"\n {self.fields} )')
        self.assertEqual(len(self.convert()), 2)

    def test_name_last(self):
        self.source.write_text(f'rom ( {self.fields} name "Base.ipf" )')
        self.assertEqual(len(self.convert()), 2)

    def test_two_records_one_line(self):
        second = self.fields.replace("12345678", "11223344")
        self.source.write_text(f'game ( rom ( name "One.ipf" {self.fields} ) rom ( name "Two.ipf" {second} ) )')
        rows = [line.split("\t") for line in self.convert()]
        self.assertEqual({row[2]: row[4] for row in rows if row[0] == ".ipf"},
                         {"12345678": "One", "11223344": "Two"})

    def test_partial_checksum(self):
        with self.source.open("a") as out:
            out.write(f'\nrom ( name "Bad.ipf" size 12 crc 12345679oops sha1 {self.sha} )')
        self.assertEqual(len(self.convert()), 2)

    def test_xml_encoding(self):
        self.source.write_bytes(self.xml.replace("Base.st", "Été.ipf").encode("utf-16"))
        self.assertTrue(any("Été" in row for row in self.convert()))

    def test_dos_path(self):
        self.source.write_text(r'rom ( name "Jeux\Titre.ipf" ' + self.fields + ' )')
        self.assertTrue(any(row.endswith("\tTitre") for row in self.convert()))

    def test_invalid_size_among_good_rows(self):
        extra = f'<rom name="Bad.st" size="unknown" crc="87654322" sha1="{self.sha}"/>'
        self.archive([(self.member, self.xml.replace("</game>", extra + "</game>"))])
        self.assertEqual(len(self.convert()), 2)

    def test_duplicate_zip_member(self):
        other = self.xml.replace("Base.st", "Other.st").replace("87654321", "87654322")
        self.archive([(self.member, self.xml), (self.member, other)])
        self.assertEqual(len(self.convert()), 3)

    def test_dat_extension_case(self):
        self.archive([(self.member.upper(), self.xml)])
        self.assertEqual(len(self.convert()), 2)

    def test_failed_import_preserves_index(self):
        self.archive([(self.member, self.xml.replace("Base.st", "ST Format Magazine Issue 01.st"))])
        self.output.write_text("index précédent\n")
        contents = self.output.with_suffix(".json")
        contents.write_text('{"ST Format 01": {"Games": null}}')
        with self.assertRaises((ValueError, TypeError, AttributeError, SystemExit)):
            self.convert("--st-format", contents)
        self.assertEqual(self.output.read_text(), "index précédent\n")


if __name__ == "__main__":
    unittest.main()
