#!/usr/bin/env python3
"""Extrait le catalogue ST/E de l'export PostgreSQL public de Demozoo."""

import argparse
from collections import defaultdict
import csv
import gzip
from pathlib import Path
import re
import stat
import tempfile


TABLES = {
    b"productions_production": (b"id", b"title", b"release_date_date", b"release_date_precision", b"supertype"),
    b"productions_production_platforms": (b"production_id", b"platform_id"),
    b"productions_production_types": (b"production_id", b"productiontype_id"),
    b"productions_productiontype": (b"id", b"name"),
}
COPY = re.compile(rb'COPY\s+(?:public|"public")\.(\w+|"[^"]+")\s*\(([^)]*)\)\s+FROM stdin;\s*$')
ESCAPE = re.compile(rb"\\(?:([0-7]{1,3})|x([0-9a-fA-F]{1,2})|(.))")
CONTROL = {b"t": b"\t", b"n": b"\n", b"r": b"\r", b"v": b"\v", b"b": b"\b", b"f": b"\f"}


def decode(value):
    def unescape(match):
        if match[1]:
            return bytes((int(match[1], 8) & 255,))
        if match[2]:
            return bytes((int(match[2], 16),))
        return CONTROL.get(match[3], match[3])

    return ESCAPE.sub(unescape, value).decode("utf-8")


def copy_rows(stream):
    completed = set()
    for header in stream:
        if not header.startswith(b"COPY "):
            continue
        match = COPY.fullmatch(header)
        name = match[1].strip(b'"') if match else None
        if name in TABLES:
            columns = [column.strip().strip(b'"') for column in match[2].split(b",")]
            indexes = [columns.index(column) for column in TABLES[name]]
        for line in stream:
            if line in (b"\\.\n", b"\\.\r\n", b"\\."):
                break
            if name in TABLES:
                fields = line.rstrip(b"\r\n").split(b"\t")
                if len(fields) != len(columns):
                    raise ValueError(f"Nombre de champs incorrect dans {name.decode()}")
                yield name, [fields[i] for i in indexes]
        else:
            raise ValueError("Bloc COPY sans terminaison")
        if name in TABLES:
            completed.add(name)
    if missing := TABLES.keys() - completed:
        raise ValueError("Tables Demozoo absentes : " + ", ".join(sorted(n.decode() for n in missing)))


def read_export(path):
    productions, platform_ids, types, type_names = {}, set(), defaultdict(list), {}
    with gzip.open(path, "rb") as stream:
        for table, fields in copy_rows(stream):
            if table == b"productions_production":
                pid, title, raw_date, precision, supertype = fields
                if supertype == b"production":
                    size = {b"y": 4, b"m": 7, b"d": 10}.get(precision, 10)
                    date = "" if raw_date == b"\\N" else raw_date.decode("ascii")[:size]
                    productions[int(pid)] = (" ".join(decode(title).split()), date)
            elif table == b"productions_production_platforms":
                pid, platform = fields
                if platform == b"9":
                    platform_ids.add(int(pid))
            elif table == b"productions_production_types":
                pid, tid = fields
                types[int(pid)].append(int(tid))
            else:
                tid, name = fields
                type_names[int(tid)] = decode(name)
    return productions, platform_ids, types, type_names


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path, help="demozoo-export.sql.gz")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    destination = args.output.resolve()
    if destination.exists() and destination.samefile(args.export):
        raise ValueError("La sortie désigne le fichier source")
    productions, platform_ids, types, type_names = read_export(args.export)
    ids = sorted(platform_ids & productions.keys(), key=lambda pid: (productions[pid][1], pid), reverse=True)
    with tempfile.TemporaryDirectory(dir=destination.parent) as tmp:
        staged = Path(tmp) / "catalogue.tsv"
        with staged.open("w", encoding="utf-8", newline="") as out:
            writer = csv.writer(out, delimiter="\t", lineterminator="\n")
            writer.writerow(("machine", "id", "titre", "type", "sortie"))
            for pid in ids:
                title, date = productions[pid]
                for tid in types[pid]:
                    if tid not in type_names:
                        raise ValueError(f"Type {tid} inconnu pour la production {pid}")
                kind = ", ".join(sorted(type_names[tid] for tid in types[pid]))
                writer.writerow(("ste", pid, title, kind, date or "-"))
        if destination.exists():
            staged.chmod(stat.S_IMODE(destination.stat().st_mode))
        staged.replace(destination)
    print(f"{len(ids)} productions ST/E")


if __name__ == "__main__":
    main()
