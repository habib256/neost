#!/usr/bin/env python3
"""Surveille 32 trames consécutives par scène, bordures comprises. Références NeoST locales."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

try:
    from PIL import Image
except ImportError:
    print("SKIP video sequences: Pillow unavailable")
    sys.exit(77)
from run_etalons import headless_cmd
from run_ikbd_menus import CASES, MCU, TOS
from suite_result import report_cases

ROOT = Path(__file__).resolve().parents[1]
REFERENCE = ROOT / "tests/video_sequences.json"
LENGTH = 32


def scenes():
    entries = {d["id"]: d for d in json.loads((ROOT / "tools/etalons.json").read_text())["etalons"]}
    st = entries["closure_bigscroll_st"]
    yield "closure_ws2", dict(st, env=dict(st["env"], NEOST_WS="2")), []
    for key in ("closure_bigscroll_st", "closure_bigscroll_ste", "overscan_demos",
                "overscan_2004_ste", "vibecoding_ste"):
        yield key, entries[key], []
    yield "pacemaker", dict(machine="ste", disk="disks/st/demos/Pacemaker 1MB.msa",
                            rom="roms/tos162uk.img", mem="1m", frames=6000,
                            scancodes_at=[[i, "39"] for i in (1500, 3000, 4500)], key_hold=8), []
    for key, index in (("froggies", 0), ("transbeauce2", 2)):
        name, start, _, inputs, *_ = CASES[index]
        yield key, dict(machine="st", disk=f"disks/st/demos/{name}.msa", rom=str(TOS),
                        mem="1m", frames=start+LENGTH, scancodes_at=[[850, "39"]],
                        key_hold=10 if index == 0 else 16), ["--ikbd-rom", str(MCU), *inputs]


def digest(data):
    return hashlib.sha256(data).hexdigest()


def signature(im):
    # La palette et les bords aident à localiser une différence du tampon complet.
    w, h = im.size
    colors = sorted(rgb for _, rgb in im.getcolors(w*h))
    borders = b"".join(im.crop(rect).tobytes() for rect in (
        (0, 0, w, h//8), (0, h-h//8, w, h), (0, 0, w//8, h), (w-w//8, 0, w, h)))
    return dict(rgb=digest(im.tobytes()), palette=digest(bytes(c for rgb in colors for c in rgb))[:16],
                borders=digest(borders)[:16], dark=im.convert("L").getextrema()[1] <= 12)


def capture(name, entry, extra, out):
    end = entry["frames"]
    start = end-LENGTH+1
    disk = ROOT / entry["disk"]
    env = {k:v for k,v in os.environ.items() if not k.startswith("NEOST_")}
    env.update(entry.get("env", {}))
    with tempfile.TemporaryDirectory() as work:
        copy = shutil.copyfile(disk, Path(work) / disk.name)
        cmd = headless_cmd(dict(entry, disk=str(copy))) + extra + [
            "--shot-from", str(start), "--shot-every", "1", "f"]
        proc = subprocess.run(cmd, cwd=work, env=env, capture_output=True, timeout=600)
        if proc.returncode or b"CPU halted" in proc.stderr:
            raise RuntimeError(proc.stderr[-500:])
        result = {}
        for i in range(start, end+1):
            with Image.open(Path(work) / f"f{i:05}.ppm") as shot:
                im = shot.convert("RGB")
                result[str(i)] = signature(im)
                if out:
                    im.save(out / f"{name}-{i}.png")
        return dict(disk=digest(copy.read_bytes()), rom=digest((ROOT / entry["rom"]).read_bytes()),
                    size=list(im.size), frames=result)


def differences(expected, actual):
    for field in ("disk", "rom", "size"):
        if actual[field] != expected[field]:
            yield field
    for frame in sorted(set(expected["frames"]) | set(actual["frames"]), key=int):
        a, b = (s["frames"].get(frame, {}) for s in (expected, actual))
        if a != b:
            yield frame + "/" + "+".join(k for k in sorted(set(a)|set(b)) if a.get(k) != b.get(k))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    cases = list(scenes())
    parser.add_argument("--only", choices=[k for k, *_ in cases])
    parser.add_argument("--out", type=Path)
    parser.add_argument("--record", type=Path, help="Write a new candidate for visual review")
    args = parser.parse_args()
    if args.record and (args.record.exists() or args.only):
        parser.error("Recording requires a new file and all cases")
    if args.out:
        args.out.mkdir(parents=True, exist_ok=True)
    expected = {} if args.record else json.loads(REFERENCE.read_text())
    if not args.record and set(expected) != {key for key, *_ in cases}:
        parser.error("Reference and scene lists differ")
    actual = {}
    failed = skipped = 0
    for name, entry, extra in cases:
        if args.only and args.only != name:
            continue
        if not all((ROOT / p).is_file() for p in (entry["rom"], entry["disk"], *([MCU] if extra else []))):
            print("SKIP", name, "missing media")
            skipped += 1
            continue
        actual[name] = capture(name, entry, extra, args.out)
        issues = [] if args.record else list(differences(expected[name], actual[name]))
        failed += bool(issues)
        print("FAIL" if issues else "OK", name, len(issues), *issues[:3], flush=True)
    if args.record and not skipped:
        with args.record.open("x") as f:
            json.dump(actual, f, indent=1)
            f.write("\n")
    report_cases(len(actual), skipped)
    if not actual and not args.record:
        return 77
    return int(bool(failed or (args.record and skipped)))


if __name__ == "__main__":
    sys.exit(main())
