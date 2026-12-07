#!/usr/bin/env python3
"""Reconnaît les disquettes locales dans un export public Atari Legend (CC BY-NC-SA 4.0)."""

import argparse
from collections import defaultdict
import csv
import gzip
import hashlib
from pathlib import Path
import re
import tempfile
import zipfile


TABLES = {
    "games", "game_releases", "media", "dumps", "menus", "menu_sets", "menu_disks",
    "menu_disk_dumps", "menu_disk_contents", "menu_software",
}
FORMATS = {"st", "stx", "msa"}
SOURCE = "https://www.atarilegend.com/data/database-dumps"


def read_export(path):
    tables = defaultdict(dict)
    table = None
    with gzip.open(path, "rt", encoding="utf-8") as dump:
        for line in dump:
            match = re.fullmatch(r"INSERT INTO `([^\x60]+)` VALUES\s*", line)
            if match:
                table = match[1] if match[1] in TABLES else None
            elif table:
                row = line.rstrip().removesuffix(",").removesuffix(";")
                if not row.startswith("(") or not row.endswith(")"):
                    raise ValueError(f"Format de ligne MariaDB inattendu dans {table}")
                fields = next(csv.reader([row[1:-1]], quotechar="'", escapechar="\\"))
                tables[table][fields[0]] = fields
                if line.rstrip().endswith(";"):
                    table = None
    if not tables["games"] or not tables["menu_disks"] or not tables["dumps"]:
        raise ValueError("Export complet Atari Legend attendu")
    return tables


def label(*parts):
    return " ".join(" ".join(part for part in parts if part and part != "NULL").split())


def game_label(tables, release_id, game_id="NULL"):
    release = tables["game_releases"].get(release_id)
    if release:
        game_id = release[1]
    game = tables["games"].get(game_id)
    if not game:
        return "", ""
    name = game[1]
    if release and release[2] not in ("NULL", "", name):
        return label(name, "–", release[2]), name
    return label(name), name


def make_catalogue(tables):
    entries = defaultdict(set)

    def add(fmt, digest, size, name, programs):
        if fmt in FORMATS and size.isdecimal() and 0 < int(size) <= 8 * 1024 * 1024:
            if name and re.fullmatch(r"[a-fA-F0-9]{128}", digest):
                entries[(fmt, int(size), digest.lower())].add((name, programs or name))

    for dump in tables["dumps"].values():
        media = tables["media"].get(dump[1])
        if media:
            name, game = game_label(tables, media[1])
            if name:
                add(dump[2], dump[3], dump[4], label(name, media[3]), label(game))

    contents = defaultdict(list)
    for row in sorted(tables["menu_disk_contents"].values(), key=lambda row: int(row[4])):
        name, _ = game_label(tables, row[5], row[6])
        software = tables["menu_software"].get(row[7])
        if not name and software:
            name = label(software[4])
        if name and name not in contents[row[3]]:
            contents[row[3]].append(name)

    for dump in tables["menu_disk_dumps"].values():
        disk = tables["menu_disks"].get(dump[1])
        menu = tables["menus"].get(disk[3]) if disk else None
        series = tables["menu_sets"].get(menu[7]) if menu else None
        if series:
            issue = menu[4] if menu[4] != "NULL" else menu[3]
            name = label(series[3], issue, disk[4])
            add(dump[4], dump[5], dump[6], name, ", ".join(contents[dump[1]]))
    return {key: next(iter(values)) for key, values in entries.items() if len(values) == 1}


def recognise(path, candidates, entries):
    fmt = path.suffix.lower().removeprefix(".")
    if fmt in FORMATS:
        size = path.stat().st_size
        if (fmt, size) in candidates:
            with path.open("rb") as source:
                digest = hashlib.sha512(source.read(size + 1)).hexdigest()
            return entries.get((fmt, size, digest))
    if fmt == "zip":
        with zipfile.ZipFile(path) as archive:
            images = [entry for entry in archive.infolist() if not entry.is_dir()
                      and "__MACOSX" not in Path(entry.filename).parts
                      and not Path(entry.filename).name.startswith("._")
                      and Path(entry.filename).suffix.lower().removeprefix(".") in FORMATS | {"ipf", "dim"}]
            if len(images) == 1:
                image, = images
                fmt = Path(image.filename).suffix.lower().removeprefix(".")
                size = image.file_size
                if (fmt, size) in candidates:
                    digest = hashlib.sha512(archive.read(image)).hexdigest()
                    return entries.get((fmt, size, digest))
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path, help="fichier public .sql.gz")
    parser.add_argument("library", type=Path, help="dossier disks de NeoST")
    args = parser.parse_args()
    if not args.library.is_dir():
        parser.error("le dossier de la ludothèque doit exister")
    try:
        entries = make_catalogue(read_export(args.export))
    except (OSError, ValueError, IndexError) as err:
        parser.error(str(err))
    candidates = {(fmt, size) for fmt, size, _ in entries}
    rows = []
    skipped = 0
    for path in sorted(args.library.rglob("*")):
        if not path.is_file():
            continue
        relative = path.relative_to(args.library).as_posix()
        if any(c in relative for c in "\t\r\n"):
            continue
        try:
            info = recognise(path, candidates, entries)
        except (OSError, zipfile.BadZipFile, RuntimeError, NotImplementedError):
            skipped += 1
            continue
        if info:
            rows.append((relative, "Atari Legend", *info, SOURCE, "CC BY-NC-SA 4.0"))
    destination = args.library / "atari-legend.tsv"
    with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", newline="",
                                     dir=args.library, delete=False) as out:
        writer = csv.writer(out, delimiter="\t", lineterminator="\n", quoting=csv.QUOTE_NONE, quotechar=None)
        writer.writerow(("disque", "groupe", "nom (CompDisks)", "logiciels", "source", "remarque"))
        writer.writerows(rows)
    Path(out.name).replace(destination)
    print(f"{len(entries)} empreintes uniques, {len(rows)} médias reconnus, {skipped} fichiers illisibles")


if __name__ == "__main__":
    main()
