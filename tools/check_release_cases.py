#!/usr/bin/env python3
"""Régressions de check_release.py : un numéro de version sauté doit être NOMMÉ dans la
section « Numéros de version sautés », la présence de la section ne suffit pas."""
import unittest

import check_release as cr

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


if __name__ == "__main__":
    unittest.main()
