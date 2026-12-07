#!/usr/bin/env python3
"""Extrait le catalogue ST/E de l'export PostgreSQL public de Demozoo."""

import argparse
from collections import defaultdict
import csv
import gzip
from pathlib import Path
import re


TABLES = {
    b"productions_production": "productions",
    b"productions_production_platforms": "platforms",
    b"productions_production_types": "types",
    b"productions_productiontype": "type_names",
}


def decode(value):
    escapes = {"t": "\t", "n": "\n", "r": "\r", "v": "\v", "b": "\b", "f": "\f"}
    return re.sub(r"\\(.)", lambda m: escapes.get(m[1], m[1]), value.decode("utf-8"))


def read_export(path):
    productions, platform_ids, types, type_names = {}, set(), defaultdict(list), {}
    table = None
    with gzip.open(path, "rb") as stream:
        for line in stream:
            if line.startswith(b"COPY public."):
                name = line.split(b" ", 2)[1].removeprefix(b"public.")
                table = TABLES.get(name)
            elif line == b"\\.\n":
                table = None
            elif table == "productions":
                fields = line.rstrip(b"\n").split(b"\t", 8)
                if fields[7] == b"production":
                    size = {b"y": 4, b"m": 7, b"d": 10}.get(fields[4], 10)
                    date = "" if fields[3] == b"\\N" else fields[3].decode("ascii")[:size]
                    productions[int(fields[0])] = (" ".join(decode(fields[1]).split()), date)
            elif table == "platforms":
                _, pid, platform = line.split()
                if platform == b"9":
                    platform_ids.add(int(pid))
            elif table == "types":
                _, pid, tid = line.split()
                types[int(pid)].append(int(tid))
            elif table == "type_names":
                tid, name, _ = line.split(b"\t", 2)
                type_names[int(tid)] = decode(name)
    if not productions or not platform_ids or not type_names:
        raise ValueError("Export Demozoo incomplet ou de format inconnu")
    return productions, platform_ids, types, type_names


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path, help="demozoo-export.sql.gz")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    productions, platform_ids, types, type_names = read_export(args.export)
    ids = sorted(platform_ids & productions.keys(), key=lambda pid: (productions[pid][1], pid), reverse=True)
    with args.output.open("w", encoding="utf-8", newline="") as out:
        writer = csv.writer(out, delimiter="\t", lineterminator="\n")
        writer.writerow(("machine", "id", "titre", "type", "sortie"))
        for pid in ids:
            title, date = productions[pid]
            kind = ", ".join(sorted(type_names[tid] for tid in types[pid] if tid in type_names))
            writer.writerow(("ste", pid, title, kind, date or "-"))
    print(f"{len(ids)} productions ST/E")


if __name__ == "__main__":
    main()
