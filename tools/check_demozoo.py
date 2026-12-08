#!/usr/bin/env python3
"""Régressions de l'import du catalogue Demozoo à partir de blocs PostgreSQL COPY."""
import contextlib
import csv
import gzip
import io
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

import import_demozoo as dz


class DemozooCases(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.dump = self.root / "source.sql.gz"
        self.out = self.root / "catalogue.tsv"
        self.blocks = [
            ("productions_production", "id title notes release_date_date release_date_precision created_at updated_at supertype extra",
             ["1\tCafé\t\t1992-10-01\tm\t-\t-\tproduction\tf"]),
            ("productions_production_platforms", "id production_id platform_id", ["2\t1\t9"]),
            ("productions_production_types", "id production_id productiontype_id", ["3\t1\t4"]),
            ("productions_productiontype", "id name path", ["4\tIntro\t0001"]),
        ]

    def export(self, newline="\n", quote=False, terminate=True):
        lines = []
        for table, columns, rows in self.blocks:
            names = columns.split()
            if quote:
                table = f'"{table}"'
                names = [f'"{name}"' for name in names]
            lines.extend([f"COPY public.{table} ({', '.join(names)}) FROM stdin;", *rows, r"\."])
        if not terminate:
            lines.pop()
        self.dump.write_bytes(gzip.compress((newline.join(lines) + newline).encode()))

    def convert(self):
        with patch.object(sys, "argv", ["import_demozoo.py", str(self.dump), str(self.out)]), \
                contextlib.redirect_stdout(io.StringIO()):
            dz.main()

    def rows(self):
        self.convert()
        with self.out.open(encoding="utf-8", newline="") as f:
            return list(csv.reader(f, delimiter="\t"))[1:]

    def test_column_order(self):
        self.blocks[1] = ("productions_production_platforms", "platform_id id production_id", ["9\t2\t1"])
        self.export()
        self.assertEqual(self.rows()[0][1], "1")

    def test_quoted_identifiers(self):
        self.export(quote=True)
        self.assertEqual(self.rows()[0][2], "Café")

    def test_crlf(self):
        self.export(newline="\r\n")
        self.assertEqual(self.rows()[0][3:], ["Intro", "1992-10"])

    def test_missing_associations_table(self):
        self.blocks.pop(2)
        self.export()
        with self.assertRaises((ValueError, SystemExit)):
            self.convert()

    def test_unterminated_copy(self):
        self.export(terminate=False)
        with self.assertRaises((ValueError, SystemExit)):
            self.convert()

    def test_numeric_byte_escapes(self):
        self.assertEqual(dz.decode(br"Caf\303\xA9"), "Café")

    def test_no_ste_matches(self):
        self.blocks[1][2][:] = ["2\t1\t17"]
        self.export()
        self.assertEqual(self.rows(), [])

    def test_output_is_source(self):
        self.export()
        original = self.dump.read_bytes()
        self.out = self.dump
        with self.assertRaises((ValueError, SystemExit)):
            self.convert()
        self.assertEqual(self.dump.read_bytes(), original)

    def test_failed_write_preserves_catalogue(self):
        self.export()
        self.out.write_bytes(b"old index")
        with patch.object(csv, "writer") as writer:
            writer.return_value.writerow.side_effect = [None, OSError("test write error")]
            with self.assertRaises((OSError, SystemExit)):
                self.convert()
        self.assertEqual(self.out.read_bytes(), b"old index")
        self.assertEqual(set(self.root.iterdir()), {self.out, self.dump})

    def test_unknown_type_reference(self):
        self.blocks[2][2][:] = ["3\t1\t999"]
        self.export()
        with self.assertRaises((ValueError, SystemExit)):
            self.convert()


if __name__ == "__main__":
    unittest.main()
