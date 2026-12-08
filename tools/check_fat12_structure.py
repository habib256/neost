#!/usr/bin/env python3
"""Régressions structurelles sur des copies en mémoire de la disquette livrée."""
import struct
import unittest

from check_disk_assets import DISK, check_fat12


class Fat12Cases(unittest.TestCase):
    def setUp(self):
        self.image = bytearray(DISK.read_bytes())
        # Géométrie du média de référence produit par make_floppy.py.
        self.root = 7 * 512
        self.progs = 14 * 512 + (4 - 2) * 1024
        self.extra = self.root + 3 * 32

    def fat(self, cluster, value):
        for sector in (1, 4):
            offset = 512 * sector + cluster * 3 // 2
            old = struct.unpack_from("<H", self.image, offset)[0]
            updated = (old & 15) | (value << 4) if cluster % 2 else (old & 0xf000) | value
            struct.pack_into("<H", self.image, offset, updated)

    def test_empty_file(self):
        self.image[self.extra:self.extra + 11] = b"EMPTY   TXT"
        self.image[self.extra + 11] = 0x20
        self.assertEqual(check_fat12(self.image), [])

    def test_volume_label(self):
        self.image[self.extra:self.extra + 11] = b"NEOST DISK "
        self.image[self.extra + 11] = 8
        self.assertEqual(check_fat12(self.image), [])

    def test_multicluster_directory(self):
        self.fat(4, 5)
        self.fat(5, 0xfff)
        self.assertEqual(check_fat12(self.image), [])

    def test_shared_cluster(self):
        self.image[self.extra:self.extra + 32] = self.image[self.root:self.root + 32]
        self.image[self.extra:self.extra + 11] = b"COPY    TXT"
        self.assertTrue(check_fat12(self.image))

    def test_orphan(self):
        self.fat(7, 0xfff)
        self.assertTrue(check_fat12(self.image))

    def test_duplicate_name(self):
        self.image[self.root + 32:self.root + 43] = self.image[self.root:self.root + 11]
        self.assertTrue(check_fat12(self.image))

    def test_inconsistent_media_descriptor(self):
        self.image[0x15] = 0xf0
        self.assertTrue(check_fat12(self.image))

    def test_wrong_self(self):
        struct.pack_into("<H", self.image, self.progs + 26, 3)
        self.assertTrue(check_fat12(self.image))

    def test_wrong_parent(self):
        struct.pack_into("<H", self.image, self.progs + 32 + 26, 4)
        self.assertTrue(check_fat12(self.image))

    def test_directory_size(self):
        struct.pack_into("<I", self.image, self.root + 2 * 32 + 28, 1024)
        self.assertTrue(check_fat12(self.image))


if __name__ == "__main__":
    unittest.main()
