#!/usr/bin/env python3
"""Convertit les DAT Atari ST de TOSEC et No-Intro en index CRC32 pour NeoST."""

import argparse
from collections import defaultdict
import json
from pathlib import Path, PurePosixPath
import re
import xml.etree.ElementTree as ET
import zipfile


def tosec_rows(pack):
    with zipfile.ZipFile(pack) as archive:
        for path in archive.namelist():
            filename = PurePosixPath(path).name
            if not re.fullmatch(r"Atari ST - .* - \[(ST|STX)\] .*\.dat", filename):
                continue
            for entry in ET.fromstring(archive.read(path)).iter("rom"):
                yield entry.attrib


def no_intro_rows(path):
    raw = path.read_text(encoding="utf-8-sig")
    if raw.lstrip().startswith("<"):
        yield from (entry.attrib for entry in ET.fromstring(raw).iter("rom"))
        return
    for entry in re.finditer(r'\brom\s*\(\s*name\s+"([^"]+)"([^\n]*)\)', raw):
        yield dict(name=entry[1], **dict(re.findall(r"\b(size|crc|sha1)\s+([0-9a-fA-F]+)", entry[2])))


def cover_contents(title, contents):
    issue = re.fullmatch(r"ST Format Magazine Issue (\d{2})\b(.*)", title)
    if not issue:
        return ""
    disk = re.search(r"\(Disk ([1-9]) of [1-9]\)", issue[2])
    suffix = "ABCDEFGHI"[int(disk[1]) - 1] if disk else ""
    return contents.get(f"ST Format {issue[1]}{suffix}", {}).get("Games", "")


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
            path = PurePosixPath(row["name"])
            extension = path.suffix.lower()
            if extension not in formats or not re.fullmatch(r"[a-fA-F0-9]{8}", row.get("crc", "")):
                continue
            if not re.fullmatch(r"[a-fA-F0-9]{40}", row.get("sha1", "")):
                continue
            size = int(row["size"])
            if not 0 < size <= 8 * 1024 * 1024:
                continue
            key = extension, size, row["crc"].lower()
            groups[key].append((row["sha1"].lower(), source, " ".join(path.stem.split())))
            count += 1
        if not count:
            parser.error(f"{source}: aucune image au format attendu")
        print(f"{source}: {count} lignes")
    contents = json.loads(args.st_format.read_text(encoding="utf-8")) if args.st_format else {}
    ambiguous = 0
    with args.output.open("w", encoding="utf-8", newline="\n") as out:
        out.write("extension\ttaille\tcrc32\tsource\tnom\tlogiciels\n")
        for (extension, size, crc), matches in sorted(groups.items()):
            if len(set(matches)) != 1:
                ambiguous += 1
                continue
            _, source, title = matches[0]
            programs = " ".join(cover_contents(title, contents).split())
            fields = f"{extension}\t{size}\t{crc}\t{source}\t{title}"
            out.write(f"{fields}\t{programs}\n" if programs else f"{fields}\n")
    print(f"{len(groups) - ambiguous} empreintes, {ambiguous} entrées ambiguës écartées")


if __name__ == "__main__":
    main()
