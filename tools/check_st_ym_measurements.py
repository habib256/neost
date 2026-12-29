#!/usr/bin/env python3
"""Recompte les mesures YM de Simoes et Tattersall, puis rejoue Sync-Square sans sortie audio.

Les archives sont locales. Le programme original est extrait dans un dossier temporaire
et piloté uniquement au clavier. Les décomptes de NeoST sont des écarts de diagnostic,
pas des mesures sur Atari. Aucune attente en secondes de l'hôte.
"""
import argparse
import array
import csv
import hashlib
import io
import itertools
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import wave
import zipfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "extern/datasheets/atari-forum"
SYNC = DATA / "29-SyncSquare"


def archive(path, digest):
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f"Unexpected reference archive: {path}")
    return zipfile.ZipFile(path)


def fixed_levels():
    # [A] Paulo Simoes, 1040 STF, Atari-Forum p182287 et p190278.
    with archive(DATA / "14-YM2149/p182287/psgtables.zip",
                 "eca98c4880146a3268309d655f52aea9b01a6c158ff589c8e585a16dce275584") as z:
        words = struct.unpack(">816H", z.read("psgstrep.tab"))
    ordered = itertools.combinations_with_replacement(range(15, -1, -1), 3)
    table = dict(zip(ordered, words, strict=True))
    expanded = [table[tuple(sorted(t, reverse=True))] for t in itertools.product(range(16), repeat=3)]
    src = (ROOT / "src/core/ym2149_fixed_vol.h").read_text().split("{", 1)[1]
    if expanded != list(map(int, re.findall(r"\b\d+\b", src))):
        raise ValueError("ST Replay table differs from the original measurements")
    print(f"ST Replay: 4096 triplets, CRC32 {zlib.crc32(struct.pack('>4096H', *expanded)):08x}")


def pcm(data, channels, rate):
    with wave.open(io.BytesIO(data)) as w:
        if (w.getnchannels(), w.getframerate(), w.getsampwidth()) != (channels, rate, 2):
            raise ValueError("Unexpected WAV format")
        samples = array.array("h", w.readframes(w.getnframes()))
        if sys.byteorder != "little":
            samples.byteswap()
        return samples[::channels]


def edge_positions(samples, threshold):
    last = 0
    for i, x in enumerate(samples):
        if abs(x) >= threshold and x:
            if last * x < 0:
                yield i
            last = x


def edges(samples, *, with_positions=False):
    # [A] Tattersall, STFM et STE, 14 juillet 2021. Méthode de fronts.tsv.
    levels = sorted(map(abs, samples))
    i, r = divmod(95 * (len(levels) - 1), 100)
    scale = levels[i] * (100 - r) + levels[i + 1] * r
    counts = []
    for percent in (35, 50, 65):
        threshold = scale * percent // 10000
        positions = list(edge_positions(samples, threshold))
        if with_positions and percent == 50:
            return positions
        counts.append(len(positions))
    return counts


def long_intervals(samples, rate):
    # F2 : l'intervalle usuel dure environ 0,97 ms. Compter les intervalles
    # doubles et mesurer leur espacement en périodes de la boucle.
    pos = edges(samples, with_positions=True)
    gaps = [i for i, (a, b) in enumerate(zip(pos, pos[1:])) if (b - a) * 10000 > 15 * rate]
    span = gaps[-1] - gaps[0] + len(gaps) - 1 if len(gaps) >= 2 else None
    return len(gaps), span


def pulses(samples, rate):
    # F0 : une impulsion très étroite peut rester d'un seul côté du seuil
    # de signe. Détecter sa variation sur 100 µs, indépendamment du continu
    # et de la polarité. Regrouper ses deux flancs sur 0,5 ms (la boucle
    # de 7756 cycles dure environ 0,97 ms). Balayer trois seuils du P99.
    lag = round(rate * 0.0001)
    slope = [abs(a - b) for a, b in zip(samples[lag:], samples)]
    peak = sorted(slope)[len(slope) * 99 // 100]
    counts = []
    for percent in (10, 15, 20):
        last = -rate
        count = 0
        for i, v in enumerate(slope):
            if v and 100 * v >= percent * peak and (i - last) * 2000 >= rate:
                last = i
                count += 1
        counts.append(count)
    return counts


def references():
    result = {}
    with archive(SYNC / "syncsquare_recordings.zip",
                 "9bf51526f52bfb928bc1c7cdbad0e9b6f12cb179467f61a728f266e93eb0f36b") as z, \
            (SYNC / "fronts.tsv").open(encoding="utf-8") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            name = row["prise"]
            samples = pcm(z.read(name), 1, 44100)
            got = edges(samples[176400:198450])
            if got != [int(row[f"inversions_{p}"]) for p in (35, 50, 65)]:
                raise ValueError(f"Edge count mismatch: {name} {got}")
            if name == "ste_f2.wav":
                gaps = long_intervals(samples[176400:198450], 44100)
                if gaps != (17, 505):
                    raise ValueError(f"Unexpected STE F2 long intervals: {gaps}")
                print(f"{name}: hardware long intervals and span {gaps}")
            if name.endswith("_f0.wav"):
                hits = pulses(samples[176400:198450], 44100)
                if hits != [517] * 3:
                    raise ValueError(f"Pulse count mismatch: {name} {hits}")
                print(f"{name}: hardware pulses {hits}")
            result[name] = got
    if len(result) != 14:
        raise ValueError("Incomplete recording set")
    print("Sync-Square: 14 recordings, 42 edge counts verified")
    return result


def replay(model, rom, reference, binary):
    with tempfile.TemporaryDirectory(prefix="neost-syncsquare-") as work:
        d = Path(work)
        with archive(SYNC / "syncsquare.zip",
                     "4a66d6775768dd012385bd09cb14f4663da07ce66356150ed03a5085925b07f2") as z:
            (d / "SOUND.PRG").write_bytes(z.read("sound.prg"))
        cmd = [binary, ROOT / "roms" / rom, "--machine", model, "--mem", "1m",
               "--no-disk", "--gemdos", d, "--gemdos-ro", "--auto", "SOUND.PRG",
               "--key-hold", "4", "--console-log", d / "period.txt", "--sound-dump", d / "out.wav"]
        # Le programme démarre en F4. Quatre flèches gauche, puis espace pour
        # chaque essai. Après la boucle de 2001 itérations, la flèche droite
        # sélectionne la période suivante. Vérifier les valeurs imprimées.
        for frame in range(540, 600, 15):
            cmd.extend(["--scancode-at", str(frame), "4b"])
        starts = range(610, 610 + 7 * 150, 150)
        for i, frame in enumerate(starts):
            if i:
                cmd.extend(["--scancode-at", str(frame - 15), "4d"])
            cmd.extend(["--scancode-at", str(frame), "39"])
        cmd.extend(["--frames", str(starts[-1] + 125)])
        subprocess.run(cmd, check=True, cwd=d, capture_output=True, timeout=180)
        periods = re.findall(r"Period: (..)", (d / "period.txt").read_text())
        if periods != ["f4", "f3", "f2", "f1"] + [f"f{i}" for i in range(7) for _ in range(2)]:
            raise ValueError(f"{model}: unexpected periods {periods}")
        samples = pcm((d / "out.wav").read_bytes(), 2, 48000)
        for i, frame in enumerate(starts):
            # Trois fenêtres disjointes de 0,5 s, de +0,25 à +1,75 s
            # après la trame d'appui sur espace (durée moyenne par trame).
            start = round(frame * len(samples) / (starts[-1] + 125)) + 12000
            if start + 72000 > len(samples):
                raise ValueError(f"{model} F{i}: truncated recording")
            counts = [edges(samples[a:a+24000]) for a in range(start, start+72000, 24000)]
            ref = reference[f"{model}_f{i}.wav"]
            print(f"{model} F{i}: hardware {ref}, NeoST {counts}")
            if model == "ste" and i == 2:
                gaps = [long_intervals(samples[a:a+24000], 48000) for a in range(start, start+72000, 24000)]
                print(f"ste F2: NeoST long intervals and spans {gaps}")
            if i == 0:
                hits = [pulses(samples[a:a+24000], 48000) for a in range(start, start+72000, 24000)]
                print(f"{model} F0: NeoST pulses {hits}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--replay", action="store_true", help="Run the original diagnostic on ST and STE")
    parser.add_argument("--binary", type=Path, default=ROOT / "build/neost-headless")
    args = parser.parse_args()
    fixed_levels()
    ref = references()
    if args.replay:
        for model, rom in (("st", "etos192uk.img"), ("ste", "etos256uk.img")):
            replay(model, rom, ref, args.binary.resolve())


if __name__ == "__main__":
    main()
