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
        entries = range(self.root, self.root + 112 * 32, 32)
        self.progs_entry = next(e for e in entries if self.image[e:e + 11] == b"PROGS      ")
        self.progs_cluster = struct.unpack_from("<H", self.image, self.progs_entry + 26)[0]
        self.progs = 14 * 512 + (self.progs_cluster - 2) * 1024
        self.extra = next(e for e in entries if self.image[e] == 0)
        self.free_cluster = next(c for c in range(2, 715) if self.fat_value(c) == 0)

    def fat_value(self, cluster):
        offset = 512 + cluster * 3 // 2
        value = struct.unpack_from("<H", self.image, offset)[0]
        return value >> 4 if cluster % 2 else value & 0xfff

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
        self.fat(self.progs_cluster, self.free_cluster)
        self.fat(self.free_cluster, 0xfff)
        self.assertEqual(check_fat12(self.image), [])

    def test_shared_cluster(self):
        self.image[self.extra:self.extra + 32] = self.image[self.root:self.root + 32]
        self.image[self.extra:self.extra + 11] = b"COPY    TXT"
        self.assertTrue(check_fat12(self.image))

    def test_orphan(self):
        self.fat(self.free_cluster, 0xfff)
        self.assertTrue(check_fat12(self.image))

    def test_duplicate_name(self):
        self.image[self.root + 32:self.root + 43] = self.image[self.root:self.root + 11]
        self.assertTrue(check_fat12(self.image))

    def test_inconsistent_media_descriptor(self):
        self.image[0x15] = 0xf0
        self.assertTrue(check_fat12(self.image))

    def test_wrong_self(self):
        struct.pack_into("<H", self.image, self.progs + 26, 0)
        self.assertTrue(check_fat12(self.image))

    def test_wrong_parent(self):
        struct.pack_into("<H", self.image, self.progs + 32 + 26, self.progs_cluster)
        self.assertTrue(check_fat12(self.image))

    def test_directory_size(self):
        struct.pack_into("<I", self.image, self.progs_entry + 28, 1024)
        self.assertTrue(check_fat12(self.image))


if __name__ == "__main__":
    unittest.main()
