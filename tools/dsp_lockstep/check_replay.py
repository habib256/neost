#!/usr/bin/env python3
"""Vérifie que la trace des écarts de chaque graine est indépendante des précédentes."""
from collections import defaultdict
from pathlib import Path
import re
import subprocess

BINARY = Path(__file__).resolve().parents[2] / "build/dsp_lockstep/dsp_lockstep"


def trace(first, count, opts):
    cmd = [BINARY, "--seed0", str(first), "--seeds", str(count), "--insns", "5000", "--verbose", *opts]
    result = subprocess.run(cmd, capture_output=True, text=True, timeout=120)
    # Le banc sort à 1 en présence d'écarts. Ce contrôle vérifie leur
    # reproductibilité, sans modifier le verdict du banc différentiel.
    summary = re.search(r": (\d+) runs, \d+ instructions compared, (\d+) mismatching", result.stdout)
    if not summary or int(summary[1]) != count or result.returncode != int(int(summary[2]) != 0):
        raise RuntimeError(f"Unexpected lockstep result ({result.returncode}): {result.stderr[-500:]}")
    lines = defaultdict(list)
    for line in result.stdout.splitlines():
        match = re.match(r"  seed (\d+) ", line)
        if match:
            lines[int(match[1])].append(line)
    for seed in range(first, first + count):
        if not lines[seed] or not lines[seed][-1].startswith(f"  seed {seed} end:"):
            raise RuntimeError(f"Incomplete trace for seed {seed}")
    return lines


def main():
    for opts in ([], ["--tos-bcr"]):
        batch = trace(1, 150, opts)
        for seed in range(1, 151):
            if trace(seed, 1, opts)[seed] != batch[seed]:
                raise RuntimeError(f"Trace depends on prior runs: seed {seed}, options {opts}")
        print(f"PASS: 150 reproducible traces (initial BCR {'$0000' if opts else '$FFFF'})")


if __name__ == "__main__":
    main()
