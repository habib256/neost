#!/usr/bin/env python3
"""Reprise d'états sans disque, générés avec les tags publiés et les EmuTOS du dépôt.

Pour enrichir le corpus, compiler le tag puis passer --generate VERSION BINAIRE.
Ne jamais régénérer les anciens états avec le lecteur en cours de développement.
"""
from __future__ import annotations

import argparse
import gzip
import hashlib
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

from run_determinism import parse_hashes
from suite_result import report_cases

ROOT = Path(__file__).resolve().parents[1]
CORPUS = ROOT / "tests" / "previous_states"
CURRENT = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
VERSIONS = ("0.7.5", "0.7.6", "0.7.7", "0.7.8")
CASES = {"st": 192, "ste": 256, "tt": 512, "falcon": 512}


def trajectory(base, work, state=None, binary=CURRENT):
    # L'empreinte complète comprend le format courant et les valeurs de
    # migration. Garder aussi le CPU et l'image pour localiser les écarts.
    frames = 60 if state else 120
    shot = Path(work) / ("resume.ppm" if state else "continuous.ppm")
    load = ["--load-state", state] if state else []
    shot.unlink(missing_ok=True)
    cmd = [Path(binary).resolve(), *base, *load, "--frames", str(frames),
           "--arch-hash-every", "20", "--state-hash-every", "20", "--screenshot", shot]
    result = subprocess.run(cmd, capture_output=True, text=True, timeout=120, check=True, cwd=work)
    cpu = dict(re.findall(r"arch-hash frame=(\d+) machine=[0-9a-f]+ cpu=([0-9a-f]{16})", result.stdout))
    full = parse_hashes(result.stdout, frames, 20)
    checkpoints = range(frames - 40, frames + 1, 20)
    if "CPU halted" in result.stderr or any(str(i) not in cpu for i in checkpoints):
        raise ValueError("CPU halted or incomplete CPU trace")
    return [cpu[str(i)] for i in checkpoints], hashlib.sha256(shot.read_bytes()).hexdigest(), [full[i] for i in checkpoints]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--generate", nargs=2, metavar=("VERSION", "BINARY"))
    parser.add_argument("--reference-reader", type=Path, help="Record migration hashes with the 0.7.7 reader")
    args = parser.parse_args()
    records = CORPUS / "migration-0.7.7.json"
    if args.reference_reader:
        ident = subprocess.check_output([args.reference_reader, "--version"], text=True, stderr=subprocess.STDOUT)
        if args.generate or ident.split()[:2] != ["neost-headless", "0.7.7"]:
            parser.error("Expected the 0.7.7 reference reader alone")
    expected = {} if args.generate or args.reference_reader else json.loads(records.read_text())
    versions = VERSIONS
    if args.generate:
        version, binary = args.generate
        ident = subprocess.check_output([binary, "--version"], text=True, stderr=subprocess.STDOUT)
        if version not in VERSIONS or ident.split()[:2] != ["neost-headless", version]:
            parser.error(f"Unexpected reference build: {ident}")
        versions = (version,)
        CORPUS.mkdir(exist_ok=True)
    failed = 0
    with tempfile.TemporaryDirectory() as tmp:
        for machine, size in CASES.items():
            base = [str(ROOT / f"roms/etos{size}uk.img"), "--machine", machine, "--no-disk",
                    "--mem", "1m" if size < 512 else "4m"]
            if not args.generate and not args.reference_reader:
                reference = trajectory(base, tmp)
            for version in versions:
                path = CORPUS / f"{version}-{machine}.state.gz"
                state = Path(tmp) / path.stem
                if args.generate:
                    subprocess.run([Path(binary).resolve(), *base, "--frames", "60", "--save-state", state],
                                   check=True, timeout=60, cwd=tmp, stdout=subprocess.PIPE)
                    path.write_bytes(gzip.compress(state.read_bytes(), mtime=0))
                    continue
                try:
                    state.write_bytes(gzip.decompress(path.read_bytes()))
                    if args.reference_reader:
                        if version in ("0.7.7", "0.7.8"):   # relus comme un démarrage neuf
                            continue
                        expected[path.name] = trajectory(base, tmp, state, args.reference_reader.resolve())
                        continue
                    got = trajectory(base, tmp, state)
                    # Le 68030 a changé de cadence en 0.7.6. Une ancienne partie
                    # ne suit donc pas toujours un démarrage neuf du cœur actuel.
                    want = reference if version in ("0.7.7", "0.7.8") else expected[path.name]
                    for name, actual, target in zip(("CPU", "screen", "full state"), got, want, strict=True):
                        if actual != target:
                            raise ValueError(f"{name} mismatch")
                    print(f"PASS {path.name}")
                except (ValueError, OSError, subprocess.CalledProcessError) as exc:
                    print(f"FAIL {path.name}: {exc} {getattr(exc, 'stderr', '')[-500:]}")
                    failed += 1
    if args.reference_reader and not failed:
        records.write_text(json.dumps(expected, indent=2, sort_keys=True) + "\n")
    elif not args.generate:
        report_cases(len(versions) * len(CASES), 0)
    return int(bool(failed))


if __name__ == "__main__":
    sys.exit(main())
