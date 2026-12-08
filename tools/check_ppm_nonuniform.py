#!/usr/bin/env python3
# =============================================================================
#  check_ppm_nonuniform.py — La capture montre-t-elle QUELQUE CHOSE ?
#
#  Contrôle minimal partagé par les smoke-tests de paquet : un écran d'une seule
#  couleur = boot raté (machine figée, écran noir, palette morte). Volontairement
#  grossier — la comparaison PIXEL, elle, est le métier des étalons
#  (tools/run_etalons.py) et exige un oracle.
#
#  Usage : python3 tools/check_ppm_nonuniform.py <capture.ppm>
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
import sys
from pathlib import Path


def parse_p6(data: bytes) -> tuple[int, int, bytes]:
    """Décode une image P6 à composantes d'un octet et ramène les couleurs à 0…255."""
    if data[:2] != b"P6" or not data[2:3].isspace():
        raise ValueError("PPM P6 attendu")
    fields, pos = [], 2
    while len(fields) < 3:
        while pos < len(data) and data[pos:pos + 1].isspace():
            pos += 1
        if data[pos:pos + 1] == b"#":
            pos = data.index(b"\n", pos) + 1
            continue
        end = pos
        while end < len(data) and data[end:end + 1].isdigit():
            end += 1
        if end == pos:
            raise ValueError("champ numérique attendu")
        fields.append(int(data[pos:end]))
        pos = end
    width, height, maxval = fields
    if not 1 <= maxval <= 255 or not data[pos:pos + 1].isspace():
        raise ValueError(f"maxval P6 invalide ou non géré ({maxval})")
    size = 3 * width * height
    # Garder un premier pixel qui vaudrait 10 ou 32. Certains outils écrivent
    # l'en-tête avec CRLF : si le raster tient après, consommer la ligne entière.
    start = pos + 1
    if data[pos:pos + 2] == b"\r\n" and len(data) == start + 1 + size:
        start += 1
    # Une capture attendue contient une seule image, même si PPM accepte les suites.
    body = data[start:]
    if not size or len(body) != size:
        raise ValueError(f"raster de taille incorrecte ({len(body)} octets pour {width}x{height})")
    if maxval < 255:
        if max(body) > maxval:
            raise ValueError(f"composante supérieure au maxval {maxval}")
        scale = bytes((v * 255 + maxval // 2) // maxval for v in range(maxval + 1))
        body = body.translate(scale.ljust(256, b"\0"))
    return width, height, body


def main() -> int:
    if len(sys.argv) != 2:
        print("usage : check_ppm_nonuniform.py <capture.ppm>", file=sys.stderr)
        return 2
    path = Path(sys.argv[1])
    if not path.is_file():
        print(f"ERREUR : {path} absent", file=sys.stderr)
        return 1
    data = path.read_bytes()
    try:
        width, height, body = parse_p6(data)
    except ValueError as e:
        print(f"ERREUR : {path} : {e}", file=sys.stderr)
        return 1
    # Des COULEURS distinctes, pas des octets : un écran uni #006000 a deux valeurs d'octet
    # (0x00 et 0x60) mais une seule couleur.
    first = body[:3]
    if body == first * (width * height):
        print(f"ERREUR : {path} est uniforme (#{first.hex()}) — le boot a échoué", file=sys.stderr)
        return 1
    distinct = len({body[i:i + 3] for i in range(0, len(body), 3)})
    print(f"OK : {path} — {width}x{height}, {distinct} couleurs distinctes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
