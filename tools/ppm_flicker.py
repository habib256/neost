#!/usr/bin/env python3
"""Compte les pixels qui changent entre captures PPM consécutives (flicker).

Usage : ppm_flicker.py DOSSIER PRÉFIXE DE À [SEUIL]

Lit DOSSIER/PRÉFIXE<trame sur 5 chiffres>.ppm pour les trames DE à À. Une paire qui
diffère de moins de SEUIL pixels (défaut 5000) est un flicker ; au-delà, c'est un
changement d'image, ignoré. Sortie 0 sans flicker, 1 avec, 2 si rien n'a pu être comparé.

Remplace `compare -metric AE` d'ImageMagick : la version 7 rend « 21845 (21845) » et non
un entier, ce que le script appelant lisait comme « pas de flicker ».
"""
import sys
from pathlib import Path


def read_ppm(path):
    """(largeur, hauteur, octets RVB) d'un PPM binaire 8 bits, ou ValueError."""
    data = Path(path).read_bytes()
    fields, pos = [], 0
    while len(fields) < 4:
        while pos < len(data) and data[pos:pos + 1].isspace():
            pos += 1
        if data[pos:pos + 1] == b"#":
            while pos < len(data) and data[pos:pos + 1] != b"\n":
                pos += 1
            continue
        end = pos
        while end < len(data) and not data[end:end + 1].isspace():
            end += 1
        if end == pos:
            raise ValueError(f"{path} : en-tête PPM tronqué")
        fields.append(data[pos:end])
        pos = end
    if fields[0] != b"P6" or fields[3] != b"255":
        raise ValueError(f"{path} : PPM binaire 8 bits attendu")
    try:
        width, height = int(fields[1]), int(fields[2])
    except ValueError:
        raise ValueError(f"{path} : dimensions PPM invalides") from None
    pixels = data[pos + 1:pos + 1 + width * height * 3]
    if width <= 0 or height <= 0 or len(pixels) != width * height * 3:
        raise ValueError(f"{path} : données PPM incomplètes")
    return width, height, pixels


def changed_pixels(a, b):
    """Nombre de pixels différents, ou None si les deux images n'ont pas la même taille."""
    if a[:2] != b[:2]:
        return None
    if a[2] == b[2]:
        return 0
    pa, pb = a[2], b[2]
    return sum(pa[i:i + 3] != pb[i:i + 3] for i in range(0, len(pa), 3))


def flicker(folder, prefix, first, last, threshold=5000):
    """(paires comparées, [(trame avant, trame après, pixels)]) sur les trames présentes."""
    pairs, found, previous = 0, [], None
    for n in range(first, last + 1):
        path = Path(folder) / f"{prefix}{n:05d}.ppm"
        if not path.is_file():
            continue
        image = read_ppm(path)
        if previous is not None:
            pairs += 1
            count = changed_pixels(previous[1], image)
            if count is not None and 0 < count < threshold:
                found.append((previous[0], n, count))
        previous = (n, image)
    return pairs, found


def main(argv):
    if len(argv) not in (5, 6):
        print(__doc__, file=sys.stderr)
        return 2
    try:
        first, last = int(argv[3]), int(argv[4])
        threshold = int(argv[5]) if len(argv) == 6 else 5000
        pairs, found = flicker(argv[1], argv[2], first, last, threshold)
    except ValueError as error:
        print(f"ppm_flicker : {error}", file=sys.stderr)
        return 2
    for before, after, count in found:
        print(f"  flicker {before:05d} -> {after:05d} : {count} px")
    worst = max((count for _, _, count in found), default=0)
    print(f"=> paires comparées : {pairs} | avec flicker : {len(found)} | pire : {worst} px")
    if pairs == 0:
        print("ppm_flicker : aucune paire de captures à comparer", file=sys.stderr)
        return 2
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
