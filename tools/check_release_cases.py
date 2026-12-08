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


if __name__ == "__main__":
    unittest.main()
