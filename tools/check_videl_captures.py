#!/usr/bin/env python3
"""Recompter les fronts VIDEL du Falcon de redpixel. Voir docs/BUS_FALCON_MESURES.md."""

import csv
import hashlib
import json
import struct
from array import array
from bisect import bisect_left as index
from collections import Counter
from itertools import accumulate, islice
from pathlib import Path
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1] / "extern/datasheets"
FORUM = ROOT / "atari-forum"


def durations(data):
    # Format numérique des .sal de ce lot (exxos/mesures/lecture.txt).
    stream = iter(data)
    for value in stream:
        if value & 64:
            value &= 63
            for byte in stream:
                value = (value << 7) | (byte & 127)
                if byte < 128:
                    break
        yield value + 1


def edges(archive, hz, start=None):
    meta = json.loads(archive.read("meta.json"))
    channels = {r["channel"]["deviceChannel"]: r["name"]
                for r in meta["data"]["rowsSettings"] if r.get("type") == "channel"}
    files = {channels[b["deviceChannel"]]: b["file"][2:] for b in meta["binData"]}

    if start is None:
        # Le relevé du démarrage ne fournit pas de borne dans le catalogue.
        header = archive.read(files["DE"])[:50]
        start = struct.unpack_from("<Q", header, 42)[0] if header[41] else 0

    def read(name, rising=False):
        data = archive.read(files[name])
        assert data[:16] == b"<SALEAE>" + struct.pack("<II", 2, 100)
        assert struct.unpack_from("<d", data, 17)[0] == hz
        pos = 43 + 8 * data[41]
        end, count = struct.unpack_from("<QQ", data, pos)
        pos += 16
        ticks = array("Q")
        for _ in range(count):
            begin, _, level, _, size = struct.unpack_from("<QQBBQ", data, pos)
            pos += 26
            block = data[pos:pos + size]
            pos += size
            # Le premier front quitte le niveau initial.
            # Cas courant de CPUCLK : une seule unité de codage par durée.
            lengths = map((1).__add__, block) if max(block, default=0) < 64 else durations(block)
            times = accumulate(lengths, initial=begin)
            ticks.extend(islice(times, 1 + (level == rising), None, 2))
        return ticks[index(ticks, start):index(ticks, end)]

    return read


def pulses(read, name, minimum):
    falls = read(name)
    for rise in read(name, True):
        i = index(falls, rise)
        if i < len(falls) and falls[i] - rise > minimum:
            yield rise


def mono(read):
    requests = list(pulses(read, "VREQ", 25))
    advance = Counter()
    for de in pulses(read, "DE", 4500):
        i = index(requests, de)
        assert i - index(requests, de - 2000) == 2
        advance[de - requests[i - 2]] += 1
    assert advance == {1625: 1467, 1626: 24789, 1627: 2347}, advance
    print("MONO: DE - first VREQ (4 ns samples)", advance)


def registers(read, number):
    clk = read("CPUCLK")
    starts, ends = read("AS"), read("AS", True)
    low, high = read("RW"), read("RW", True)
    ack = read("DSACK1") if number != 4 else None
    periods = Counter()
    for select in read("VCS", True):
        i = index(starts, select) - 1
        a, b, c = starts[i], ends[index(ends, select)], starts[i + 1]
        assert a < select < b < c
        j = index(clk, a)
        assert index(clk, b) - j == 3
        if ack is not None:
            first = ack[index(ack, a)]
            assert index(clk, first) == j + 1 and clk[j + 1] - first in (3, 4)
        mode = "R" if high[index(high, select) - 1] > low[index(low, select) - 1] else "W"
        periods[mode, index(clk, c) - j] += 1
    assert periods == {("R", 4): 3, ("R", 5): 16, ("W", 4): 24,
                       ("W", 5): 8, ("W", 6): 3}, periods
    print(number, "AS to next AS (CPUCLK)", periods)


def refresh(read, clk, ras, ends):
    # CAS avant RAS, puis retard par rapport à la grille de 192 horloges
    # la plus tardive qu'aucun rafraîchissement ne précède.
    low, high = read("CAS0"), read("CAS0", True)
    events = []
    for edge in ras:
        a, b = index(low, edge), index(high, edge)
        if a and b and low[a - 1] > high[b - 1]:
            events.append(edge)
    assert len(events) == 83639
    phases = [index(clk, t) - 192 * i for i, t in enumerate(events)]
    origin = min(phases)
    assert max(phases) - origin == 28
    gaps = Counter()
    for t, phase in zip(events, phases):
        if phase - origin <= 3:
            continue
        j = index(ends, t)
        assert j > 0
        gaps[index(clk, t) - index(clk, ends[j - 1])] += 1
    print("CBR lag > 3 clocks: previous VLD end to RAS", gaps)
    assert set(gaps) == {3}


def bursts(read, hz):
    clk, ras = read("CPUCLK"), read("RAS0")
    requests = list(pulses(read, "VREQ", hz // 10_000_000))
    loads, ends = read("VLD", True), read("VLD")
    refresh(read, clk, ras, ends)
    assert len(requests) == 316800 and len(loads) == len(ends) == 288000
    spans, latency, spacing = Counter(), Counter(), Counter()
    for j, load in enumerate(loads):
        i = index(requests, load) - 1
        assert i == j + j // 10
        start = ras[index(ras, load)]
        assert start < ends[j]
        tick = index(clk, start)
        spans[index(clk, ends[j]) - tick] += 1
        if j % 10 == 0:
            latency[tick - index(clk, requests[i])] += 1
            second = ras[index(ras, loads[j + 1])]
            spacing[index(clk, second) - tick] += 1
    assert spans == {19: 255600, 22: 3600, 9: 28800}, spans
    assert min(latency) == 5 and spacing.most_common(1)[0][0] == 25
    print(hz, "RAS to VLD end", spans, "first VREQ to RAS", latency, "RAS spacing", spacing)


def main():
    if not __debug__:
        raise SystemExit("Run without -O to enable checks")
    checked = set()
    for table in (FORUM / "15-Falcon-bus/captures.tsv", ROOT / "exxos/mesures/sources.tsv"):
        with table.open(encoding="utf-8") as source:
            for row in csv.DictReader(source, delimiter="\t"):
                number = int(row.get("id", 0))
                path = FORUM / (row.get("fichier") or row["chemin"])
                if number not in (1, 2, 4, 5, 6) and path.name != "Falcon VIDEL signals MONO.sal":
                    continue
                assert hashlib.sha256(path.read_bytes()).hexdigest() == row["sha256"], path
                checked.add(number)
                with ZipFile(path) as archive:
                    if number == 0:
                        mono(edges(archive, 250_000_000))
                    else:
                        hz = int(row["Hz"])
                        read = edges(archive, hz, int(row["debut"]))
                        if number >= 4:
                            registers(read, number)
                        else:
                            bursts(read, hz)
    assert checked == {0, 1, 2, 4, 5, 6}, checked


if __name__ == "__main__":
    main()
