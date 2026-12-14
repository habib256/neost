#!/usr/bin/env python3
"""Régression son DMA STE et Mega STE, sans oracle externe.

La cartouche joue une sinusoïde originale en boucle à 50 kHz. Elle vérifie les
deux polarités du Timer A, les acquittements et la continuité du WAV. Les deux
lecteurs locaux du manifeste ajoutent un contrôle de jeux de tampons et de son
sur des passages stables. Verdicts de régression NeoST, sans référence au fer.
"""
from __future__ import annotations

import argparse
from bisect import bisect_right
from array import array
import json
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import wave

from run_game_replay import compare_argv
from timing_extended import Assembler
from title_cmd import HEADLESS, ROOT, neost_cmd, parse

FRAME_CYCLES = 160256
BUS_HZ = 8021248  # Quartz PAL du profil nominal du banc.
RATE = 48000
ROM = ROOT / "roms/etos256uk.img"
PATTERN = bytes(int(round(80 * math.sin(2 * math.pi * i / 100))) & 255 for i in range(100))


def cartridge(machine: str, rising: bool) -> bytes:
    a = Assembler()
    a.w(0x46FC, 0x2700, 0x2E7C)
    a.long(0x10000)                                    # pile
    a.byte(0x820A, 2)
    if machine == "megaste":
        a.byte(0x8E0D, 0x40)                          # SCU : niveau 6 du MFP
    for reg in (0xFA07, 0xFA09, 0xFA13, 0xFA15, 0xFA19):
        a.byte(reg, 0)
    a.w(0x207C)
    a.long(0x20000)                                    # tampon en RAM
    for i in range(0, 400, 2):
        a.w(0x30FC, (PATTERN[i % 100] << 8) | PATTERN[(i + 1) % 100])
    a.vector(0x134, "timer_a")
    a.byte(0xFA17, 0x40)
    a.byte(0xFA03, 0x10 if rising else 0)
    a.byte(0xFA1F, 1)
    a.byte(0xFA07, 0x20)
    a.byte(0xFA13, 0x20)
    a.byte(0xFA19, 8)
    for reg, value in ((0x8903, 2), (0x8905, 0), (0x8907, 0), (0x890F, 2),
                       (0x8911, 1), (0x8913, 0x90), (0x8921, 0x83), (0x8901, 3)):
        a.byte(reg, value)
    a.label("wait")
    a.w(0x4E72, 0x2500)
    a.branch(0x6000, "wait")
    a.label("timer_a")
    a.w(0x4E73)
    return a.finish()[0]


def capture(cmd: list[str], work: Path) -> tuple[dict, array]:
    log, wav = work / "run.log", work / "audio.wav"
    with log.open("w") as stream:
        cp = subprocess.run([*cmd, "--quartz", "pal", "--sound-dump", str(wav)],
                            cwd=ROOT, stdout=stream, stderr=subprocess.STDOUT, timeout=180,
                            env={**os.environ, "NEOST_DMASND_EVENTS": "1"})
    text = log.read_text()
    if cp.returncode or "CPU halted" in text or not wav.is_file():
        raise ValueError(f"{work.name}: headless failed ({log})")
    events: dict[str, list[dict[str, int]]] = {"end": [], "timer-a": [], "iack": []}
    for line in text.splitlines():
        if line.startswith("[dma-audio] "):
            _, event, *fields = line.split()
            values = {}
            for field in fields:
                key, value = field.split("=")
                values[key] = int(value, 16 if key in {"mode", "start", "end"} else 10)
            events[event].append(values)
    with wave.open(str(wav)) as f:
        if (f.getframerate(), f.getnchannels(), f.getsampwidth()) != (RATE, 2, 2):
            raise ValueError(f"{work.name}: expected 48 kHz stereo PCM")
        samples = array("h", f.readframes(f.getnframes()))
    if sys.byteorder == "big":
        samples.byteswap()
    return events, samples


def window(events: list[dict], start: int, end: int) -> list[dict]:
    return [e for e in events if start <= e["cycle"] < end]


def audio_window(pcm: array, start: int, end: int) -> array:
    first = start * RATE // BUS_HZ
    stop = end * RATE // BUS_HZ
    if 2 * stop > len(pcm):
        raise ValueError("WAV ends before the observation window")
    return pcm[2 * first:2 * stop:2]


def check_audio(pcm: array, name: str, frequency: float | None = None) -> float:
    # Vérifie aussi les fenêtres courtes : un RMS global masquerait un trou.
    block = RATE // 100
    if len(pcm) < 10 * block:
        raise ValueError(f"{name}: incomplete audio window")
    minimum = min(math.sqrt(sum(x * x for x in pcm[i:i+block]) / block)
                  for i in range(0, len(pcm) - block + 1, block))
    if minimum < 50:
        raise ValueError(f"{name}: quiet audio window (minimum RMS {minimum:.1f})")
    if frequency is not None:
        crossings = [i for i in range(1, len(pcm)) if pcm[i-1] <= 0 < pcm[i]]
        if len(crossings) < 40 or not all(90 <= b - a <= 102 for a, b in zip(crossings, crossings[1:])):
            raise ValueError(f"{name}: periodic audio was interrupted")
        actual = (len(crossings) - 1) * RATE / (crossings[-1] - crossings[0])
        if abs(actual - frequency) > 1:
            raise ValueError(f"{name}: wrong tone frequency ({actual:.2f} Hz)")
    return minimum


def test_cartridge(work: Path, machine: str, rising: bool) -> None:
    name = f"{machine}-{'rise' if rising else 'fall'}"
    work = work / name
    work.mkdir()
    cart = work / "sound.cart"
    cart.write_bytes(cartridge(machine, rising))
    events, samples = capture([str(HEADLESS), str(ROM), "--machine", machine, "--no-disk",
                               "--frames", "13", "--cart", str(cart)], work)
    start, end = 2 * FRAME_CYCLES, 12 * FRAME_CYCLES
    # Calcule le cycle attendu à partir de la fin de chaque tampon, puis filtre
    # la fenêtre après ce calcul pour gérer un cycle qui franchit sa limite.
    expected = []
    for e in events["end"]:
        if (e["mode"], e["start"], e["end"], e["repeat"]) != (0x83, 0x20000, 0x20190, 1):
            raise ValueError(f"{name}: unexpected DMA buffer {e}")
        cycle = e["cycle"]
        if rising:
            cycle = (cycle // 4 + 8) * 4
        if start <= cycle < end:
            expected.append(cycle)
    req = window(events["timer-a"], start, end)
    if len(expected) != 25 or req != [
            {"cycle": cycle, "edge": int(rising), "ctrl": 8} for cycle in expected]:
        raise ValueError(f"{name}: incorrect Timer A sequence ({len(req)} requests, {len(expected)} expected)")
    check_ack(events, expected, name)
    rms = check_audio(audio_window(samples, start, end), name, 500.66)
    print(f"OK {name}: {len(req)} buffers, requests and acknowledgements, min RMS {rms:.0f}")


def check_ack(events: dict, expected: list[int], name: str) -> None:
    wanted = set(expected)
    acknowledgements = [e for e in events["iack"] if e["request"] in wanted]
    if [e["request"] for e in acknowledgements] != expected:
        raise ValueError(f"{name}: wrong number or order of Timer A acknowledgements")
    if any(not 0 <= e["cycle"] - e["request"] < 1000 for e in acknowledgements):
        raise ValueError(f"{name}: Timer A acknowledgement outside the expected service window")


def test_replay(work: Path, row: dict, first: int, last: int, mode: int,
                expected_count: int, timer_ctrl: int, delta_range: tuple[int, int]) -> None:
    name = row["id"]
    disk = ROOT / row["disk"]
    media = [disk, ROOT / row["rom"]]
    if "disk_b" in row:
        media.append(ROOT / row["disk_b"])
    if not all(path.is_file() for path in media):
        print(f"SKIP {name}: local media missing")
        return
    work = work / name
    work.mkdir()
    row = {**row, "frames": [last], "keys": [at for at in row["keys"] if at <= last]}
    args = parse([str(work), str(disk), *compare_argv(row, work), "--fdc-seed", "1"])
    events, samples = capture(neost_cmd(disk, args, work), work)
    start, end = first * FRAME_CYCLES, last * FRAME_CYCLES
    ends = window(events["end"], start, end)
    requests = window(events["timer-a"], start, end)
    if len(ends) != expected_count or any(e["mode"] != mode for e in ends):
        raise ValueError(f"{name}: wrong DMA buffer count or mode ({len(ends)}, expected {expected_count})")
    if len(requests) != expected_count or any(r["ctrl"] != timer_ctrl for r in requests):
        raise ValueError(f"{name}: incorrect Timer A count or mode ({len(requests)}, expected {expected_count})")
    fetches = [e["cycle"] for e in events["end"] if e["mode"] == mode]
    irq_cycles = [r["cycle"] for r in requests]
    previous = [bisect_right(fetches, cycle) - 1 for cycle in irq_cycles]
    if any(i < 0 for i in previous) or len(set(previous)) != expected_count:
        raise ValueError(f"{name}: each Timer A request must follow a distinct final fetch")
    delays = [cycle - fetches[i] for cycle, i in zip(irq_cycles, previous)]
    if not all(delta_range[0] <= delay <= delta_range[1] for delay in delays):
        raise ValueError(f"{name}: fetch to Timer A was {min(delays)}..{max(delays)} cycles")
    check_ack(events, irq_cycles, name)
    rms = check_audio(audio_window(samples, start, end), name)
    print(f"OK {name}: {expected_count} buffers, requests and acknowledgements, "
          f"fetch to Timer A {min(delays)}..{max(delays)} cycles, min RMS {rms:.0f}")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", type=Path, help="répertoire neuf où garder les traces et les WAV")
    args = ap.parse_args()
    temporary = tempfile.TemporaryDirectory(prefix="neost-ste-dma-audio-") if args.out is None else None
    work = Path(temporary.name) if temporary is not None else args.out.resolve()
    try:
        if temporary is None:
            work.mkdir(parents=True)
        for machine in ("ste", "megaste"):
            for rising in (False, True):
                test_cartridge(work, machine, rising)
        replays = {r["id"]: r for r in json.loads(
            (ROOT / "tests/replays/replays.json").read_text())["replays"]}
        # Just Musix 2 : 25 kHz stéréo, Timer A en mode délai. Lethal Xcess :
        # 12,5 kHz stéréo, Timer A compte les descentes de TAI au dernier fetch.
        test_replay(work, replays["just_musix_ste"], 1130, 1170, 0x02, 40, 4, (16650, 16710))
        test_replay(work, replays["lethal_xcess_ste"], 2250, 2350, 0x01, 106, 8, (0, 0))
        return 0
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        print(f"FAIL {error}", file=sys.stderr)
        return 1
    finally:
        if temporary is not None:
            temporary.cleanup()


if __name__ == "__main__":
    sys.exit(main())
