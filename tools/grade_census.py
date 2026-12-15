#!/usr/bin/env python3
"""Inventaire des marqueurs de preuve dans les commentaires C++ et Objective-C++."""
import argparse
from collections import Counter, defaultdict
import hashlib
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BASE = Path(__file__).with_name("grade_baseline.json")
TREES = ("src", "extern/moira/Moira")
SUFFIXES = {".cpp", ".hpp", ".h", ".mm"}
TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)
GRADE = re.compile(r"\[([A-F])(?:-RTL)?\]")
REV = re.compile(r"(?:@\s*(?:[\w.-]+\s+)?|\bcommit\s+)(?:[a-f0-9]{7,40}|r\d{3,}|v?\d+\.\d+(?:\.\d+)*)\b", re.I)
TEST = re.compile(r"tranch[ée]|à mesurer|mesurer sur|à vérifier sur|à confirmer sur", re.I)
CHIPS = ("Shifter", "VideoGlue", "VideoCounter", "Mfp", "Ikbd", "Hd6301", "Fdc",
         "Dsp56001", "Blitter", "Cpu68k", "Moira", "DmaSound", "YM2149", "Videl", "Scc")


def component(path):
    if path.startswith("extern/moira/"):
        return "Moira"
    stem = Path(path).stem
    return next((c for c in CHIPS if stem.startswith(c)), stem)


def comments(text):
    # Regrouper les lignes // contiguës, avec retour aux numéros du source.
    block = []
    pos, start = 0, 1
    for m in TOKEN.finditer(text):
        if not m[0].startswith("/"):
            continue
        start += text.count("\n", pos, m.start())
        pos = m.start()
        if block and start > block[-1][0] + 1:
            yield block
            block = []
        for offset, line in enumerate(m[0].splitlines()):
            block.append((start + offset, line.strip().lstrip("/* ")))
    if block:
        yield block


def annotations(text):
    for block in comments(text):
        body = "\n".join(line for _, line in block)
        marks = list(GRADE.finditer(body))
        for i, marker in enumerate(marks):
            line = body.count("\n", 0, marker.start())
            end = marks[i+1].start() if i+1 < len(marks) else len(body)
            note = body[marker.start():end]
            yield block[line][0], marker[1], note


def sources(tag):
    if tag:
        paths = subprocess.check_output(["git", "ls-tree", "-r", "--name-only", tag, *TREES],
                                        cwd=ROOT, text=True).splitlines()
    else:
        paths = sorted(p.relative_to(ROOT).as_posix() for tree in TREES for p in (ROOT/tree).rglob("*"))
    for name in paths:
        if Path(name).suffix in SUFFIXES:
            data = (subprocess.check_output(["git", "show", f"{tag}:{name}"], cwd=ROOT)
                    if tag else (ROOT/name).read_bytes())
            yield name, data.decode("utf-8", errors="replace")


def census(files):
    counts = defaultdict(Counter)
    issues = []
    missing = Counter()
    locations = {}
    for path, text in files:
        for line, grade, note in annotations(text):
            counts[path][grade] += 1
            if grade == "D" and not REV.search(note):
                # Sans numéro de ligne : déplacer une citation ne la modifie pas.
                key = path + ":" + " ".join(note.split())[:100]
                fingerprint = hashlib.sha256(key.encode()).hexdigest()[:20]
                missing[fingerprint] += 1
                locations[fingerprint] = f"{path}:{line} {note.splitlines()[0]}"
            elif grade != "F" or TEST.search(note):
                continue
            issues.append(f"{path}:{line} {note.splitlines()[0]}")
    return counts, issues, missing, locations


def totals(counts):
    result = Counter()
    for grades in counts.values():
        result.update(grades)
    return {g: result[g] for g in "ABCDEF"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline-tag", help="rebuild the baseline from a published git tag")
    parser.add_argument("--details", action="store_true")
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    files, issues, missing, locations = census(sources(args.baseline_tag))
    if not files:
        parser.error("No annotated sources")
    total = totals(files)
    if args.baseline_tag:
        BASE.write_text(json.dumps(dict(tag=args.baseline_tag, totals=total, missing=missing),
                                   indent=2, sort_keys=True) + "\n")
        return 0
    base = json.loads(BASE.read_text())
    chips = defaultdict(Counter)
    for name, grades in files.items():
        chips[component(name)].update(grades)
    delta = {g: total[g] - base["totals"][g] for g in total}
    print("Grades:", total, "change since", base["tag"], delta)
    print(f"Review: {sum(missing.values())} D without revision, {len(issues)-sum(missing.values())} F without test")
    if args.json:
        args.json.write_text(json.dumps(dict(files=files, components=chips, totals=total, delta=delta,
                                             review=issues), indent=2, ensure_ascii=False, sort_keys=True) + "\n")
    if args.details:
        for name, grades in sorted(chips.items()):
            print(name, dict(grades))
        print(*issues, sep="\n")
    new = missing - Counter(base["missing"])
    if new:
        print(f"FAIL: {sum(new.values())} new or changed D citations without a revision")
        for key in new:
            print(locations[key])
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
