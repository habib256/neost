#!/usr/bin/env python3
"""Régressions de check_release.py : un numéro de version sauté doit être NOMMÉ dans la
section « Numéros de version sautés », la présence de la section ne suffit pas ; le bandeau
du README suit la dernière release ; l'index « Versions archivées » du CHANGELOG et les
en-têtes des archives docs/archive/CHANGELOG_*.md nomment les mêmes versions."""
import unittest

import check_release as cr
from check_version_cases import VersionCases  # noqa: F401

SECTION = "# Changelog\n\n## Numéros de version sautés\n\nLa 0.5.3 n'a jamais été publiée.\n\n## 0.5.2 — x\n"


class HoleCases(unittest.TestCase):
    def test_named_hole_is_documented(self):
        self.assertEqual(cr.undocumented(["0.5.3"], SECTION), [])

    def test_other_hole_is_not_excused_by_the_section(self):
        self.assertEqual(cr.undocumented(["0.5.3", "0.7.2"], SECTION), ["0.7.2"])

    def test_mention_outside_the_section_does_not_count(self):
        text = SECTION + "\nLa 0.7.2 est citée ici, hors de la section.\n"
        self.assertEqual(cr.undocumented(["0.7.2"], text), ["0.7.2"])

    def test_longer_number_is_not_a_mention(self):
        text = SECTION.replace("0.5.3", "0.5.31 et 10.5.3")
        self.assertEqual(cr.undocumented(["0.5.3"], text), ["0.5.3"])

    def test_without_section_every_hole_is_missing(self):
        self.assertEqual(cr.undocumented(["0.5.3"], "# Changelog\n"), ["0.5.3"])


BANNER = ("> Latest release **0.7.8** (17 December 2026): [What's new](docs/release-notes/0.7.8.md) ·\n"
          "\n- 0.7.8 writes **v100 save states**. Use the same ROM.\n")


class ReadmeCases(unittest.TestCase):
    def test_banner_follows_the_last_release(self):
        self.assertEqual(cr.readme_errors(BANNER, "0.7.8", "2026-12-17", {"0.7.8.md"}), [])

    def test_stale_banner_is_reported(self):
        errs = cr.readme_errors(BANNER.replace("0.7.8", "0.7.7"), "0.7.8", "2026-12-17", {"0.7.8.md"})
        self.assertEqual(len(errs), 3)   # version, lien des notes, ligne des états

    def test_missing_notes_and_wrong_date(self):
        errs = cr.readme_errors(BANNER, "0.7.8", "2026-12-18", set())
        self.assertEqual(len(errs), 2)

    def test_no_banner(self):
        self.assertEqual(len(cr.readme_errors("# NeoST\n", "0.7.8", None, {"0.7.8.md"})), 1)


# CHANGELOG réduit à sa version courante et à son index : les versions closes vivent dans les archives.
INDEX = ("# Changelog\n\n## 0.8.0 — x (2026-12-30)\n\n## Versions archivées\n\n"
         "| Version | Archive |\n|---|---|\n"
         "| [0.7.9](docs/archive/CHANGELOG_0.7.md#079--x) | série 0.7 |\n"
         "| [0.7.8](docs/archive/CHANGELOG_0.7.md) | série 0.7 |\n"
         "| [0.6.5](docs/archive/CHANGELOG_0.6.md) | série 0.6 |\n"
         "\n## Numéros de version sautés\n\nLa 0.5.3 n'a jamais été publiée.\n")
ARCHIVED = {"CHANGELOG_0.6.md": ["0.6.5"], "CHANGELOG_0.7.md": ["0.7.9", "0.7.8"]}


class ArchiveCases(unittest.TestCase):
    """archive_errors : une archive retirée, renommée ou tronquée ne doit pas sortir ses versions du compte sans bruit."""

    def test_index_and_archives_agree(self):
        self.assertEqual(cr.archive_errors(INDEX, ["0.8.0"], ARCHIVED), [])

    def test_removed_archive_is_reported_for_each_version(self):
        # Fichier supprimé ou renommé : ses deux versions restent à l'index et n'ont plus d'en-tête.
        errs = cr.archive_errors(INDEX, ["0.8.0"], {"CHANGELOG_0.6.md": ["0.6.5"]})
        self.assertEqual(len(errs), 2)
        self.assertTrue(all("CHANGELOG_0.7.md" in e for e in errs))

    def test_truncated_archive_is_reported(self):
        # En-tête « ## 0.7.8 » perdue : la ligne d'index ne mène plus à rien.
        errs = cr.archive_errors(INDEX, ["0.8.0"], dict(ARCHIVED, **{"CHANGELOG_0.7.md": ["0.7.9"]}))
        self.assertEqual(len(errs), 1)
        self.assertIn("0.7.8", errs[0])

    def test_archived_version_missing_from_the_index(self):
        errs = cr.archive_errors(INDEX.replace("| [0.6.5](docs/archive/CHANGELOG_0.6.md) | série 0.6 |\n", ""),
                                 ["0.8.0"], ARCHIVED)
        self.assertEqual(len(errs), 1)
        self.assertIn("absente de l'index", errs[0])

    def test_index_pointing_at_the_wrong_file(self):
        errs = cr.archive_errors(INDEX.replace("[0.6.5](docs/archive/CHANGELOG_0.6.md)",
                                               "[0.6.5](docs/archive/CHANGELOG_0.7.md)"), ["0.8.0"], ARCHIVED)
        self.assertEqual(len(errs), 1)
        self.assertIn("0.6.5", errs[0])

    def test_version_lives_in_one_place_only(self):
        # La même en-tête dans CHANGELOG.md et dans une archive, puis dans deux archives.
        errs = cr.archive_errors(INDEX, ["0.8.0", "0.7.9"], ARCHIVED)
        self.assertEqual(len(errs), 1)
        self.assertIn("CHANGELOG.md ET", errs[0])
        errs = cr.archive_errors(INDEX, ["0.8.0"], dict(ARCHIVED, **{"CHANGELOG_0.6.md": ["0.6.5", "0.7.8"]}))
        self.assertTrue(any("deux en-têtes" in e for e in errs))

    def test_version_indexed_twice(self):
        errs = cr.archive_errors(INDEX.replace("| [0.7.8]", "| [0.7.9](docs/archive/CHANGELOG_0.7.md) | bis |\n| [0.7.8]"),
                                 ["0.8.0"], ARCHIVED)
        self.assertEqual(len(errs), 1)
        self.assertIn("deux fois", errs[0])

    def test_without_index_every_archived_version_is_reported(self):
        errs = cr.archive_errors("# Changelog\n\n## 0.8.0 — x\n", ["0.8.0"], ARCHIVED)
        self.assertEqual(len(errs), 3)

    def test_link_outside_the_index_section_does_not_count(self):
        # Un lien vers l'archive cité ailleurs dans le CHANGELOG n'est pas une ligne d'index.
        text = INDEX.replace("| [0.6.5](docs/archive/CHANGELOG_0.6.md) | série 0.6 |\n", "")
        text = text.replace("## 0.8.0 — x (2026-12-30)\n", "## 0.8.0 — x (2026-12-30)\n\nAvant : [0.6.5](docs/archive/CHANGELOG_0.6.md).\n")
        self.assertEqual(len(cr.archive_errors(text, ["0.8.0"], ARCHIVED)), 1)


if __name__ == "__main__":
    unittest.main()
