#!/usr/bin/env python3
"""Convertit les DAT Atari ST de TOSEC et No-Intro en index CRC32 pour NeoST."""

import argparse
import codecs
from collections import defaultdict
import json
from pathlib import Path, PurePosixPath
import re
import stat
import tempfile
import xml.etree.ElementTree as ET
import zipfile


def tosec_rows(pack):
    with zipfile.ZipFile(pack) as archive:
        for member in archive.infolist():
            filename = PurePosixPath(member.filename).name
            if not re.fullmatch(r"Atari ST - .* - \[(ST|STX)\] .*\.dat", filename, re.IGNORECASE):
                continue
            for entry in ET.fromstring(archive.read(member)).iter("rom"):
                yield entry.attrib


def no_intro_rows(path):
    raw = path.read_bytes()
    utf16 = raw.startswith((codecs.BOM_UTF16_LE, codecs.BOM_UTF16_BE))
    if utf16 or raw.removeprefix(codecs.BOM_UTF8).lstrip().startswith(b"<"):
        yield from (entry.attrib for entry in ET.fromstring(raw).iter("rom"))
        return

    # Les parenthèses d'un titre entre guillemets font partie du nom.
    # Dans un bloc rom, chaque clé prend le jeton suivant pour valeur.
    tokens = re.finditer(r'"[^"]*"|[^\s()"]+|[()"]', raw.decode("utf-8-sig"))
    previous = None
    row = None
    key = None
    for match in tokens:
        token = match[0]
        if token == '"':
            raise ValueError(f"{path}: chaîne DAT non terminée")
        if row is None:
            if token == "(" and previous == "rom":
                row = {}
        elif token == ")":
            if key is not None:
                raise ValueError(f"{path}: valeur absente pour {key}")
            yield row
            row = None
        elif token == "(":
            raise ValueError(f"{path}: bloc inattendu dans une notice rom")
        elif key is None:
            key = token.lower()
        else:
            row[key] = token[1:-1] if token.startswith('"') else token
            key = None
        previous = token.lower()
    if row is not None:
        raise ValueError(f"{path}: notice rom non terminée")


def cover_contents(title, contents):
    issue = re.fullmatch(r"ST Format Magazine Issue (\d{2})\b(.*)", title)
    if not issue:
        return ""
    disk = re.search(r"\(Disk ([1-9]) of [1-9]\)", issue[2])
    suffix = "ABCDEFGHI"[int(disk[1]) - 1] if disk else ""
    key = f"ST Format {issue[1]}{suffix}"
    info = contents.get(key, {})
    if not isinstance(info, dict) or not isinstance(info.get("Games", ""), str):
        raise ValueError(f"{key}: champ Games invalide")
    return info.get("Games", "")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tosec", type=Path, required=True, help="ZIP officiel de DAT")
    parser.add_argument("--no-intro", type=Path, required=True, help="DAT Atari ST IPF")
    parser.add_argument("--st-format", type=Path, help="index des contenus de ST Format")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    groups = defaultdict(list)
    for source, rows, formats in (
        ("TOSEC", tosec_rows(args.tosec), {".st", ".stx"}),
        ("No-Intro", no_intro_rows(args.no_intro), {".ipf"}),
    ):
        count = 0
        for row in rows:
            path = PurePosixPath(row.get("name", "").replace("\\", "/"))
            extension = path.suffix.lower()
            if extension not in formats or not re.fullmatch(r"[a-fA-F0-9]{8}", row.get("crc", "")):
                continue
            if not re.fullmatch(r"[a-fA-F0-9]{40}", row.get("sha1", "")):
                continue
            digits = row.get("size", "")
            if not re.fullmatch(r"[0-9]+", digits):
                continue
            digits = digits.lstrip("0")
            if not digits or len(digits) > 7:
                continue
            size = int(digits)
            if size > 8 * 1024 * 1024:
                continue
            key = extension, size, row["crc"].lower()
            groups[key].append((row["sha1"].lower(), source, " ".join(path.stem.split())))
            count += 1
        if not count:
            parser.error(f"{source}: aucune image au format attendu")
        print(f"{source}: {count} lignes")
    contents = json.loads(args.st_format.read_text(encoding="utf-8")) if args.st_format else {}
    ambiguous = 0
    destination = args.output.resolve()
    with tempfile.TemporaryDirectory(dir=destination.parent) as tmp:
        staged = Path(tmp) / "index.tsv"
        with staged.open("w", encoding="utf-8", newline="\n") as out:
            out.write("extension\ttaille\tcrc32\tsource\tnom\tlogiciels\n")
            for (extension, size, crc), matches in sorted(groups.items()):
                if len(set(matches)) != 1:
                    ambiguous += 1
                    continue
                _, source, title = matches[0]
                programs = " ".join(cover_contents(title, contents).split())
                fields = f"{extension}\t{size}\t{crc}\t{source}\t{title}"
                out.write(f"{fields}\t{programs}\n" if programs else f"{fields}\n")
        if destination.exists():
            staged.chmod(stat.S_IMODE(destination.stat().st_mode))
        staged.replace(destination)
    print(f"{len(groups) - ambiguous} empreintes, {ambiguous} entrées ambiguës écartées")


if __name__ == "__main__":
    main()
