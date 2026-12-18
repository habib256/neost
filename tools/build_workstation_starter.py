#!/usr/bin/env python3
"""Fabrique le disque de départ des paquets de bureau : Ocean et Graphite dans un seul flux LZMA.

Sortie (par défaut build/workstation/) :
  starter.lzma  les deux images IDE bout à bout, format LZMA « alone » ; le dictionnaire de
                32 Mio couvre une image entière, si bien que la seconde ne coûte presque rien ;
  starter.ini   position, taille et CRC-32 de chaque image, empreintes des archives d'origine.

Le bureau (src/util/WorkstationStarter) décompresse l'image du thème choisi dans le dossier
de données de l'utilisateur. Aucun disque personnel n'est lu. Chaque image est le profil
complet de tools/workstation.py (terminal compris), plus README.TXT sur C: ; licences et
sources : packaging/workstation/SOURCES.txt.
"""

import argparse
import hashlib
import lzma
from pathlib import Path
import tempfile
import zlib

from workstation import PROFILES, ROOT, install, sha

DICT = 32 << 20          # au moins une image (31 Mio)
THEMES = ("ocean", "graphite")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", type=Path, default=ROOT / "build" / "workstation")
    parser.add_argument("--cache", type=Path, default=ROOT / "build" / "os-media")
    parser.add_argument("--offline", action="store_true")
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    sections, images = [], []
    with tempfile.TemporaryDirectory(prefix="neost-starter-") as work:
        offset = 0
        for theme in THEMES:
            profile = Path(work) / PROFILES[theme][0]
            install(argparse.Namespace(profile=profile, theme=theme, cache=args.cache, mint=None, fvdi=None,
                                       offline=args.offline), package=True)
            data = (profile / "workstation.img").read_bytes()
            manifest = dict(line.split("=", 1) for line in
                            (profile / "workstation.ini").read_text(encoding="ascii").splitlines() if "=" in line)
            _, width, height = PROFILES[theme]
            sections.append(f"[{theme}]\noffset={offset}\nsize={len(data)}\ncrc32={zlib.crc32(data):08x}\n"
                            f"resolution={width}x{height}\nmint_sha256={manifest['mint_sha256']}\n"
                            f"fvdi_sha256={manifest['fvdi_sha256']}\n")
            images.append(data)
            offset += len(data)
        filters = [{"id": lzma.FILTER_LZMA1, "preset": 9, "dict_size": DICT}]
        packed = lzma.compress(b"".join(images), format=lzma.FORMAT_ALONE, filters=filters)
    rom = ROOT / "roms" / "etos512us.img"
    header = (f"[starter]\nformat=1\narchive=starter.lzma\narchive_size={len(packed)}\n"
              f"archive_sha256={hashlib.sha256(packed).hexdigest()}\nrom_sha256={sha(rom)}\n")
    # Écrire à côté puis renommer : un paquet ne prend jamais un disque à moitié écrit.
    for name, payload in (("starter.lzma", packed), ("starter.ini", ("\n".join([header] + sections)).encode("ascii"))):
        part = args.out / (name + ".part")
        part.write_bytes(payload)
        part.replace(args.out / name)
    print(f"Workstation starter: {args.out / 'starter.lzma'} ({len(packed)} bytes for {len(images)} disks)")


if __name__ == "__main__":
    main()
