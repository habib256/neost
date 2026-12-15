#!/usr/bin/env python3
"""Comparaison locale des démarrages ST/STE avec Hatari. Aucun média envoyé ou téléchargé."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import hashlib
from html import escape
import json
from pathlib import Path
import re
import sys

from PIL import Image
import compare_titles
import title_cmd
from suite_result import report_cases

ROOT = Path(__file__).resolve().parents[1]
MODELS = {"st": "tos104uk.img", "ste": "tos162uk.img"}


# Bureau GEM sans fenêtre ouverte, observé avec les deux TOS du banc.
# Une autre disposition du bureau ne sera pas reconnue.
DESKTOP = {
    "st": "f29aa23ad6fcdd8c71921d27107a86de82782f85f0b43da8c439a1c27e40e168",
    "ste": "99a5410c89a830f8fda6495566c9a64691344e928e2979f87af31c7b544656f8",
}


def discover(folders):
    # Écarter les suites explicites et les copies identiques, garder les éditions distinctes.
    seen = set()
    for folder in folders:
        for p in sorted(folder.rglob("*"), key=lambda f: f.as_posix().casefold()):
            if p.suffix.lower() not in {".st", ".msa", ".stx", ".dim"} or not p.is_file():
                continue
            if re.search(r"(?:disk|disc|side|[-_]d)[ _-]*[2-9b-h](?![a-z0-9])|_[b-h]$|\d{3}[b-h]$", p.stem, re.I):
                continue
            h = hashlib.sha256(p.read_bytes()).hexdigest()
            if h not in seen:
                seen.add(h)
                yield p.resolve(), h


def classify(row, folder):
    alerts = []
    if row.get("neost_halted"):
        alerts.append("NeoST CPU halted")
    if row.get("hatari_halted"):
        alerts.append("Hatari CPU halted")
    if row.get("crash_frames"):
        alerts.append("TOS crash marker")
    if row.get("error"):
        return alerts + ["Incomplete"]
    frames = list(row["frames"].values())
    if not frames:
        return alerts + ["Incomplete"]
    if len(frames) >= 3 and len({f["neost_rgb_sha256"] for f in frames[-3:]}) == 1:
        alerts.append("Static samples")
    with Image.open(folder / (frames[-1]["key"] + "_n.png")) as im:
        if im.convert("L").point(lambda x: 255 if x > 12 else 0).histogram()[255] < im.width*im.height*.005:
            alerts.append("Dark final screen")
    if frames[-1]["neost_rgb_sha256"] == DESKTOP.get(row.get("machine")):
        alerts.append("GEM desktop")
    if frames[-1].get("colors") == 1 and "Dark final screen" not in alerts:
        alerts.append("Uniform final screen")
    if any(f["diff"] > 5 for f in frames):
        alerts.append("Image difference > 5%")
    return alerts


def compare(job):
    path, digest, machine, rom, directory, period = job
    folder = directory / (digest[:20] + "-" + machine)
    folder.mkdir()
    args = title_cmd.parse([str(folder), str(path), "--machine", machine, "--rom", str(rom),
                            "--mem", "1m", "--frames", ",".join(str(i*period) for i in range(1, 5)),
                            "--window", "6", "--step", "2"])
    args.watch_crash = True
    row = compare_titles.one(path, args, folder)
    row.update(machine=machine, rom=rom.name, folder=folder.name, source=str(path), sha256=digest)
    row["alerts"] = classify(row, folder)
    (folder / "result.json").write_text(json.dumps(row, indent=2))
    print(machine, path.name, row["alerts"], row.get("error", ""), flush=True)
    return row


def regressions(rows, previous):
    # Le même nom de fichier peut désigner plusieurs éditions. Exiger les mêmes
    # octets de disque, la même machine et les mêmes points de contrôle.
    def key(r):
        return r["sha256"], r["machine"]
    by_disk = {key(r): r for r in rows}
    changes = []
    for old in previous:
        new = by_disk.get(key(old))
        title = old["machine"] + " " + old["disk"]
        if not new:
            changes.append(title + " | missing")
            continue
        def rom_hash(row):
            return next((h for p, h in row["media_sha256"].items() if Path(p).name == row["rom"]), None)
        if old.get("error"):
            continue
        if new.get("error") or old["frames"].keys() != new["frames"].keys():
            changes.append(title + " | incomplete or different frames")
        elif not rom_hash(old) or rom_hash(old) != rom_hash(new):
            changes.append(title + " | different ROM")
        else:
            changed = [f for f, v in old["frames"].items()
                       if v["neost_rgb_sha256"] != new["frames"][f]["neost_rgb_sha256"]]
            if changed:
                changes.append(title + " | RGB " + ", ".join(changed))
            if set(new["alerts"]) - set(old["alerts"]):
                changes.append(title + " | new alert")
    return changes


def report(rows, out, changes=()):
    rows.sort(key=lambda r: (not r.get("error"), not r.get("neost_halted"), not r.get("crash_frames"),
                             not r["alerts"], r["disk"], r["machine"]))
    (out / "results.json").write_text(json.dumps(rows, indent=2))
    page = ['''<!doctype html><meta charset="utf-8"><title>NeoST · Boot checks</title>
<style>body{background:#121c27;color:#edf4fa;font:15px system-ui;margin:3%}
article{border-top:1px solid #546779;padding:14px 0}img{width:12%;vertical-align:middle}
figure{display:inline;margin:0}a{color:#86d3ff}b{color:#ffd691}p{line-height:1.6}</style>
<h1>NeoST · ST / STE</h1><p>Local boot samples only. Left image in each pair is NeoST, right is Hatari.
Static screens, TOS markers and pixel differences require review. No gameplay verdict.</p>''']
    page.append(f'<p>{len(rows)} runs · {sum(bool(r["alerts"]) for r in rows)} flagged</p>')
    counts = Counter(a for row in rows for a in row["alerts"])
    page.append("<p>" + " · ".join(f"{escape(a)} ({n})" for a, n in counts.most_common()) + "</p>")
    if changes:
        page.append("<h2>Changes to review</h2><ul>" +
                    "".join(f"<li>{escape(item)}</li>" for item in changes) + "</ul>")
    page.append("""<label>Filter by title, machine or alert <input type="search" id="query"></label>
<script>document.getElementById('query').oninput = function () {
 for (const article of document.querySelectorAll('article'))
   article.hidden = !article.textContent.toLowerCase().includes(this.value.toLowerCase());
}</script>""")
    for row in rows:
        base = row["folder"]
        label = ", ".join(row["alerts"]) or "No alert"
        page.append(f'<article><a href="{base}/result.json">{escape(row["disk"])}</a> · {row["machine"].upper()} · '
                    f'{escape(row["rom"])} · <b>{escape(label)}</b><p>{escape(row.get("error",""))}</p>')
        captions = []
        for f, v in row["frames"].items():
            captions.append(f'{f} / {v["hatari_vbl"]} · {v["diff"]:.2f}%')
            for side in "nh":
                src = f'{base}/{v["key"]}_{side}.png'
                if (out/src).is_file():
                    page.append(f'<a href="{src}"><img loading="lazy" src="{src}" alt="{side} {f}"></a>')
        page.append("<p>" + " &nbsp; | &nbsp; ".join(captions) + "</p></article>")
    (out / "index.html").write_text("".join(page), encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("folders", nargs="+", type=Path)
    parser.add_argument("--limit", type=int, default=100)
    parser.add_argument("--period", type=int, default=300)
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--baseline", type=Path, help="Compare against a previous local results.json")
    args = parser.parse_args()
    previous = json.loads(args.baseline.read_text()) if args.baseline else []
    if any(not p.is_dir() for p in args.folders):
        parser.error("Expected disk folders")
    if args.limit < 1 or args.period < 10 or args.jobs < 1:
        parser.error("Expected positive limit and jobs, period >= 10")
    roms = {m: ROOT / "roms" / r for m, r in MODELS.items()}
    for p in [compare_titles.HEADLESS, compare_titles.HATARI, *roms.values(), *args.folders]:
        if not p.exists():
            parser.error(f"Missing: {p}")
    from itertools import islice
    disks = list(islice(discover(args.folders), args.limit))
    if not disks:
        parser.error("No disks")
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=False)
    jobs = [(p, h, m, rom, out, args.period) for p, h in disks for m, rom in roms.items()]
    with ThreadPoolExecutor(args.jobs) as pool:
        rows = list(pool.map(compare, jobs))
    changes = regressions(rows, previous)
    report(rows, out, changes)
    for change in changes:
        print("REVIEW", change)
    report_cases(len(rows), 0)
    return int(bool(changes) or any(r.get("error") or r.get("neost_halted") for r in rows))


if __name__ == "__main__":
    sys.exit(main())
