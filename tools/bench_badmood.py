#!/usr/bin/env python3
"""Mesure locale de Hangar, Falcon030 VGA. Médias privés fournis par l'utilisateur."""

import argparse
import hashlib
import json
import os
import platform
import re
import resource
import shutil
import statistics
import struct
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def launcher():
    """Mshrink puis Pexec(0, C:\\BADMOOD.TOS, '-warp 1 1', env hérité)."""
    text = bytearray.fromhex(
        "2a6f0004 4fed0f00 2f3c00001000 2f0d 4267 3f3c004a "
        "4e41 4fef000c 42a7 487a0000 487a0000 4267 3f3c004b "
        "4e41 4fef0010 4267 4e41"
    )
    for offset, value in [
        (text.index(bytes.fromhex("487a")) + 6, b"C:\\BADMOOD.TOS\0"),
        (text.index(bytes.fromhex("487a")) + 2, b"\x09-warp 1 1\r\0"),
    ]:
        struct.pack_into(">h", text, offset, len(text) - offset)
        text.extend(value)
    return struct.pack(">H6IH", 0x601A, len(text), 0, 0, 0, 0, 0, 1) + text


def execute(command, log, env=None):
    with log.open("wb") as stream:
        start = time.monotonic()
        subprocess.run(
            command,
            cwd=ROOT,
            env=env,
            stdout=stream,
            stderr=stream,
            check=True,
            timeout=300,
        )
        return time.monotonic() - start


def prepare_hatari(command, output, env):
    fifo = output / "commands"
    log = output / "prepare-hatari.log"
    with (
        log.open("wb") as stream,
        subprocess.Popen(
            command + ["--cmd-fifo", fifo],
            cwd=ROOT,
            env=env,
            stdout=stream,
            stderr=stream,
        ) as proc,
    ):
        try:
            deadline = time.monotonic() + 180
            while time.monotonic() < deadline:
                if proc.poll() is not None:
                    raise RuntimeError(f"Hatari exited: {log}")
                if not fifo.exists():
                    time.sleep(0.05)
                    continue
                fd = os.open(fifo, os.O_WRONLY | os.O_NONBLOCK)
                with os.fdopen(fd, "w") as stream_out:
                    stream_out.write("hatari-debug evaluate VBL\n")
                time.sleep(0.25)
                values = re.findall(r"#(\d+) \(dec\)", log.read_text(errors="replace"))
                if values and int(values[-1]) >= 4900:
                    break
            else:
                raise TimeoutError("Hatari warmup")
            fifo.write_text(
                f'hatari-debug screenshot "{output}/hatari-spawn.png"\n'
                "hatari-event keydown 0x4d\n"
                f'hatari-debug statesave "{output}/hatari.sav"\n'
                "hatari-shortcut quit\n"
            )
            proc.wait(timeout=30)
        finally:
            if proc.poll() is None:
                proc.kill()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path)
    parser.add_argument("output", type=Path, help="nouveau dossier de résultats")
    parser.add_argument("--neo", type=Path, default=ROOT / "build/neost-headless")
    parser.add_argument(
        "--hatari", type=Path, default=ROOT / "extern/hatari/build/src/hatari"
    )
    parser.add_argument("--rom", type=Path, default=ROOT / "roms/tos404.img")
    args = parser.parse_args()
    out = args.output.resolve()
    if args.game.resolve() in (out, *out.parents):
        parser.error("output must be outside the game directory")
    if not (args.game / "DOOMU.WAD").is_file():
        parser.error("Ultimate Doom DOOMU.WAD missing from the game directory")
    out.mkdir(parents=True, exist_ok=False)
    disk = out / "C"
    shutil.copytree(args.game, disk)
    (disk / "START.TOS").write_bytes(launcher())
    rom, neo, hat = [p.resolve() for p in (args.rom, args.neo, args.hatari)]
    n = [
        neo,
        rom,
        "--machine",
        "falcon",
        "--mem",
        "14m",
        "--monitor",
        "vga",
        "--no-disk",
        "--gemdos",
        disk,
        "--gemdos-ro",
        "--auto",
        "C:\\START.TOS",
    ]
    h = [
        hat,
        "--machine",
        "falcon",
        "--cpulevel",
        "3",
        "--cpuclock",
        "16",
        "--cpu-exact",
        "on",
        "--compatible",
        "on",
        "--mmu",
        "off",
        "--fpu",
        "none",
        "--dsp",
        "emu",
        "--tos",
        rom,
        "--memsize",
        "14",
        "--monitor",
        "vga",
        "--harddrive",
        disk,
        "--protect-hd",
        "on",
        "--auto",
        "C:\\START.TOS",
        "--fast-forward",
        "on",
        "--frameskips",
        "0",
        "--sound",
        "48000",
        "--confirm-quit",
        "off",
        "--alert-level",
        "fatal",
        "--statusbar",
        "off",
        "--drive-led",
        "off",
    ]
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    execute(
        n
        + [
            "--frames",
            "4900",
            "--save-state",
            out / "neo.state",
            "--screenshot",
            out / "neo-spawn.ppm",
        ],
        out / "prepare-neo.log",
    )
    prepare_hatari(h, out, env)
    if not (out / "hatari.sav").is_file():
        raise RuntimeError(f"Hatari snapshot missing: {out}")
    frames = 3600
    commands = {
        "neo": n
        + [
            "--load-state",
            out / "neo.state",
            "--scancode-at",
            "1",
            "4d",
            "--key-hold",
            "3600",
            "--frames",
            str(frames),
            "--sound-dump",
            os.devnull,
        ],
        "hatari": h + ["--memstate", out / "hatari.sav", "--run-vbls", str(frames)],
    }
    files = [
        neo,
        hat,
        rom,
        disk / "default.cfg",
        disk / "badmood.tos",
        disk / "DOOMU.WAD",
        disk / "BM102U.WAD",
        disk / "START.TOS",
    ]
    result = {
        "frames": frames,
        "platform": platform.platform(),
        "commands": {k: list(map(str, v)) for k, v in commands.items()},
        "sha256": {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in files},
        "runs": [],
    }
    result["versions"] = {
        name: subprocess.check_output([binary, "--version"], text=True).strip()
        for name, binary in [("neo", neo), ("hatari", hat)]
    }
    cache = hashlib.sha256()
    for path in sorted((disk / "BMC").rglob("*")):
        if path.is_file():
            cache.update(path.relative_to(disk).as_posix().encode() + b"\0")
            cache.update(hashlib.sha256(path.read_bytes()).digest())
    result["bmc_tree_sha256"] = cache.hexdigest()
    result["load_at_start"] = os.getloadavg()
    for i in range(5):
        for name in ("neo", "hatari") if i % 2 == 0 else ("hatari", "neo"):
            log = out / f"{name}-{i + 1}.log"
            before = resource.getrusage(resource.RUSAGE_CHILDREN)
            load = os.getloadavg()[0]
            duration = execute(commands[name], log, env if name == "hatari" else None)
            after = resource.getrusage(resource.RUSAGE_CHILDREN)
            cpu = (after.ru_utime - before.ru_utime) + (
                after.ru_stime - before.ru_stime
            )
            if (
                name == "hatari"
                and "Memory state file restored:" not in log.read_text()
            ):
                raise RuntimeError(f"Hatari failed to restore the level: {log}")
            print(f"{name} {i + 1}: {duration:.3f}s", flush=True)
            result["runs"].append(
                {
                    "engine": name,
                    "seconds": duration,
                    "cpu_seconds": cpu,
                    "load_1min": load,
                }
            )
            (out / "times.json").write_text(json.dumps(result, indent=2) + "\n")
    for name in commands:
        values = [r["seconds"] for r in result["runs"] if r["engine"] == name]
        print(f"{name}: median {statistics.median(values):.3f}s")


if __name__ == "__main__":
    main()
