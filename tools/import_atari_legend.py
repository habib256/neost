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


INSERT = re.compile(r"\s*INSERT\s+INTO\s+\x60([^\x60]+)\x60\s+VALUES\b", re.IGNORECASE)
TOKEN = re.compile(r"'(?:''|\\.|[^'\\])*'|[(),;]|[^\s,();']+", re.DOTALL)
ESCAPED = re.compile(r"''|\\(.)", re.DOTALL)
ESCAPES = {"0": "\0", "b": "\b", "n": "\n", "r": "\r", "t": "\t", "Z": "\x1a",
           "%": r"\%", "_": r"\_"}


def sql_tokens(line, dump):
    """Jetons d'un INSERT ; le point-virgule rend la suite de la ligne à l'appelant."""
    pos = 0
    while True:
        if pos == len(line):
            line = next(dump, "")
            if not line:
                raise ValueError("INSERT MariaDB incomplet")
            pos = 0
        if line[pos].isspace():
            pos += 1
            continue
        token = TOKEN.match(line, pos)
        if token is None:  # chaîne entre apostrophes qui continue à la ligne suivante
            more = next(dump, "")
            if not more:
                raise ValueError("Chaîne MariaDB non terminée")
            line = line[pos:] + more
            pos = 0
            continue
        pos = token.end()
        yield token[0]
        if token[0] == ";":
            yield line[pos:]
            return


def read_values(line, dump, rows):
    tokens = sql_tokens(line, dump)
    while next(tokens) == "(":
        fields = []
        while True:
            token = next(tokens)
            if token in ("(", ")", ",", ";"):
                raise ValueError("Valeur MariaDB attendue")
            if token.startswith("'"):
                token = ESCAPED.sub(lambda m: "'" if m[0] == "''" else ESCAPES.get(m[1], m[1]), token[1:-1])
            elif token.upper() == "NULL":
                token = None
            fields.append(token)
            sep = next(tokens)
            if sep == ")":
                break
            if sep != ",":
                raise ValueError("Virgule attendue entre champs MariaDB")
        rows[fields[0]] = fields
        sep = next(tokens)
        if sep == ";":
            return next(tokens)
        if sep != ",":
            break
    raise ValueError("Liste de notices MariaDB invalide")


def read_export(path):
    tables = defaultdict(dict)
    with gzip.open(path, "rt", encoding="utf-8-sig") as dump:
        for line in dump:
            while match := INSERT.match(line):
                if match[1] not in TABLES:
                    break
                line = read_values(line[match.end():], dump, tables[match[1]])
    if not tables["games"] or not tables["menu_disks"] or not tables["dumps"]:
        raise ValueError("Export complet Atari Legend attendu")
    return tables


def label(*parts):
    return " ".join(" ".join(part for part in parts if part).split())


def game_label(tables, release_id, game_id=None):
    release = tables["game_releases"].get(release_id)
    if release:
        game_id = release[1]
    game = tables["games"].get(game_id)
    if not game:
        return "", ""
    name = game[1]
    if release and release[2] not in (None, "", name):
        return label(name, "–", release[2]), name
    return label(name), name


def make_catalogue(tables):
    entries = defaultdict(set)

    def add(fmt, digest, size, name, programs):
        fmt = (fmt or "").lower()
        if fmt in FORMATS and size and size.isdecimal() and 0 < int(size) <= 8 * 1024 * 1024:
            if name and re.fullmatch(r"[a-fA-F0-9]{128}", digest or ""):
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
            issue = menu[4] if menu[4] is not None else menu[3]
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
                      and Path(entry.filename).suffix.lower().removeprefix(".") in FORMATS | {"ipf", "dim", "ctr"}]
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
    with tempfile.TemporaryDirectory(dir=args.library) as tmp:
        staged = Path(tmp) / destination.name
        with staged.open("w", encoding="utf-8", newline="") as out:
            writer = csv.writer(out, delimiter="\t", lineterminator="\n", quoting=csv.QUOTE_NONE, quotechar=None)
            writer.writerow(("disque", "groupe", "nom (CompDisks)", "logiciels", "source", "remarque"))
            writer.writerows(rows)
        staged.chmod(0o600)  # même accès privé que le NamedTemporaryFile historique
        staged.replace(destination)
    print(f"{len(entries)} empreintes uniques, {len(rows)} médias reconnus, {skipped} fichiers illisibles")


if __name__ == "__main__":
    main()
