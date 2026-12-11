#!/usr/bin/env python3
"""Mesures invitées de Hangar, hors chronométrage. Reprend les états de bench_badmood."""

import argparse
import csv
import json
import os
import re
import subprocess
import tempfile
from collections import Counter
from pathlib import Path

FRAMES = 241


def run(command, log, env):
    with log.open("wb") as stream:
        subprocess.run(
            command, env=env, stdout=stream, stderr=stream, check=True, timeout=300
        )


def pictures(paths):
    from PIL import Image, ImageChops, ImageStat

    previous = None
    changed = set()
    for frame, path in enumerate(paths, 1):
        with Image.open(path) as image:
            w, h = image.size
            center = image.convert("RGB").crop((w // 3, h // 3, 2 * w // 3, 3 * h // 5))
        if previous is not None:
            delta = ImageStat.Stat(ImageChops.difference(previous, center)).mean
            if sum(delta) / 3 > 1:
                changed.add(frame)
        previous = center
    return changed


def buffer_changes(engine, path):
    previous = None
    first = None
    changed = set()
    frame = 0
    for line in path.read_text().splitlines():
        if engine == "neo":
            match = re.match(r"=== videl \(frame (\d+)\)", line)
            if match:
                frame = int(match[1])
            base = re.search(r"Monitor VGA .* base \$([0-9A-F]+)", line)
        else:
            match = re.match(r"VBL (\d+) video_cyc", line)
            if match:
                current = int(match[1])
                if first is None:
                    first = current
                frame = current - first + 1
            base = re.search(r"\$ff820d Screen base write:.*\(screen: 0x(\w+)\)", line)
        if base:
            address = int(base[1], 16)
            if previous is not None and address != previous:
                changed.add(frame)
            previous = address
    if not changed:
        raise ValueError(f"No screen buffer changes in {path}")
    return changed


def cpu_sample(engine, path):
    # Horloge de trace NeoST sur le bus à ~8 MHz ; Hatari compte ici à ~16 MHz.
    # Seules les boucles courtes directement identifiables au port ISR sont comptées.
    neo = engine == "neo"
    pattern = (
        r"cyc=(\d+) (\w+): (.*?)\s+D0="
        if neo
        else r"cpu video_cyc=.*? (\d+) : (\w+) .{24} (.*)"
    )
    row = re.compile(pattern)
    regs = re.compile(r"(A\d)=([0-9A-F]{8})")
    before = previous = first = None
    retry_cycles = retries = instructions = 0
    and_cycles = Counter()
    with path.open() as trace:
        for line in trace:
            m = row.match(line)
            if not m:
                continue
            tick = int(m[1]) * (2 if neo else 1)
            pc = m[2]
            op = "".join(m[3].lower().split())
            status = op.startswith(("and.b", "btst", "tst.b", "move.b"))
            if status and neo:
                status = "FFA202" in line and any(
                    f"({reg.lower()})" in op and value.endswith("FFA202")
                    for reg, value in regs.findall(line)
                )
            elif status:
                status = "==$ffffa202" in op
            if first is None:
                first = tick
            if previous and previous[3] and previous[2].startswith("and.bd7,(a5)"):
                and_cycles[tick - previous[0]] += 1
            if (
                before
                and before[3]
                and status
                and pc == before[1]
                and previous[2].startswith("b")
            ):
                retries += 1
                retry_cycles += tick - before[0]
            before, previous = previous, (tick, pc, op, status)
            instructions += 1
    if first is None or not retries:
        raise ValueError(f"No DSP status polling in {path}")
    return {
        "instructions": instructions,
        "elapsed_cpu_clocks": previous[0] - first,
        "retry_clocks": retry_cycles,
        "retries": retries,
        "and_status_clocks": dict(and_cycles),
    }


def inspect(directory, with_cpu):
    out = directory / "observations"
    out.mkdir(exist_ok=True)
    env = dict(
        os.environ,
        SDL_AUDIODRIVER="dummy",
        SDL_VIDEODRIVER="dummy",
        NEOST_TRACE_CYC="1",
    )
    commands = json.loads((directory / "times.json").read_text())["commands"]
    n = commands["neo"][: commands["neo"].index("--frames")]
    h = commands["hatari"][: commands["hatari"].index("--run-vbls")]
    result = {}
    with tempfile.TemporaryDirectory(dir=out) as folder:
        tmp = Path(folder)
        args = [
            "--frames",
            str(FRAMES),
            "--shot-every",
            "1",
            str(tmp / "n"),
            "--inspect-at",
            "1",
            "mmu,cpu,dsp",
        ]
        for frame in range(1, FRAMES):
            args.extend(["--inspect-at", str(frame), "videl"])
        run(n + args, out / "neo-videl.log", env)
        run(
            h
            + [
                "--run-vbls",
                str(FRAMES),
                "--avirecord",
                "on",
                "--avi-vcodec",
                "png",
                "--png-level",
                "1",
                "--avi-file",
                tmp / "h.avi",
                "--trace",
                "video_vbl,videl",
                "--trace-file",
                out / "hatari-videl.log",
            ],
            out / "hatari.log",
            env,
        )
        run(
            [
                "ffmpeg",
                "-v",
                "error",
                "-i",
                tmp / "h.avi",
                "-map",
                "0:v:0",
                "-vf",
                "scale=320:239:flags=neighbor",
                "-fps_mode",
                "passthrough",
                tmp / "h%05d.ppm",
            ],
            out / "decode.log",
            env,
        )
        for engine, prefix in [("neo", "n"), ("hatari", "h")]:
            paths = sorted(tmp.glob(prefix + "*.ppm"))
            if len(paths) != FRAMES:
                raise ValueError(
                    f"{engine}: expected {FRAMES} screen captures, got {len(paths)}"
                )
            changed = pictures(paths)
            flips = buffer_changes(engine, out / f"{engine}-videl.log")
            with (out / f"{engine}-frames.csv").open("w", newline="") as f:
                rows = csv.writer(f)
                rows.writerow(["frame", "buffer_changed", "scene_changed"])
                rows.writerows(
                    (i, int(i in flips), int(i in changed))
                    for i in range(1, FRAMES + 1)
                )
            result[engine] = {
                "frames": FRAMES,
                "scene_changes": len(changed),
                "buffer_changes": len(flips),
                "scene_after_flip": sum(i - 1 in flips for i in changed),
            }
            if with_cpu:
                trace = tmp / "instructions.txt"
                args = (
                    n + ["--frames", "36", "--trace", trace, "--regs"]
                    if engine == "neo"
                    else h
                    + [
                        "--run-vbls",
                        "36",
                        "--trace",
                        "cpu_disasm,cpu_video_cycles",
                        "--trace-file",
                        trace,
                    ]
                )
                run(args, out / f"{engine}-cpu.log", env)
                result[engine]["cpu"] = cpu_sample(engine, trace)
    report = json.dumps(result, indent=2)
    (out / "results.json").write_text(report + "\n")
    print(report)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument(
        "--cpu", action="store_true", help="trace des boucles DSP pendant 36 VBL"
    )
    args = parser.parse_args()
    inspect(args.directory.resolve(), args.cpu)
