#!/usr/bin/env python3
"""Compare la rotation dans Hangar sur Falcon030 et DFB1 avec un même DEFAULT.CFG."""
import argparse
import hashlib
import json
import re
import shutil
import subprocess
import zipfile
from pathlib import Path

from bench_badmood import ROOT, launcher


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def measure(args, name, executable):
    work = args.output / name
    drive = work / 'C'
    shutil.copytree(args.game, drive)
    cfg = next(p for p in drive.iterdir() if p.name.lower() == 'default.cfg')
    program = next(p for p in drive.iterdir() if p.name.lower() == 'badmood.tos')
    if executable:
        with zipfile.ZipFile(args.accel) as z:
            program.write_bytes(z.read('platforms/dfb1_50/' + executable))
    (drive / 'START.TOS').write_bytes(launcher())
    state = work / 'hangar.state'
    command = [str(args.neo), str(args.rom), '--machine', 'falcon', '--mem', '14m',
               '--falcon-cpu', 'dfb1' if executable else '68030', '--monitor', 'vga',
               '--no-disk', '--gemdos', str(drive), '--gemdos-ro', '--auto', r'C:\START.TOS']
    def run(options, log):
        with log.open('wb') as stream:
            subprocess.run(command + options, stdout=stream, stderr=subprocess.STDOUT, check=True)
    run(['--frames', '4900', '--save-state', str(state), '--dump-at', '4899', '5a4', '8',
         str(work / 'ramtop'), '--screenshot', str(work / 'hangar.ppm')], work / 'boot.log')
    ramtop = int.from_bytes((work / 'ramtop').read_bytes()[:4], 'big')
    if ramtop != (0x05000000 if executable else 0):
        raise ValueError(f'{name}: unexpected _ramtop ${ramtop:08x}')
    options = ['--load-state', str(state), '--frames', str(args.frames), '--scancode-at', '1',
               '4d', '--key-hold', str(args.frames), '--inspect-at', '0', 'cpu,dsp,mmu']
    for frame in range(args.frames):
        options.extend(['--inspect-at', str(frame), 'videl'])
    log = work / 'rotation.log'
    run(options, log)
    data = log.read_text()
    bases = re.findall(r'Monitor VGA .* base \$([0-9A-F]+)', data)
    rates = re.findall(r'Timing: [^\n]+ / ([\d.]+) Hz', data)
    if len(bases) != args.frames or len(rates) != args.frames:
        raise ValueError(f'{name}: incomplete VIDEL capture')
    seconds = sum(1 / float(hz) for hz in rates[1:])
    flips = [a != b for a, b in zip(bases, bases[1:])]
    # Une scène figée après le premier échange ne constitue pas un résultat.
    if not any(flips[:300]) or not any(flips[-300:]):
        raise ValueError(f'{name}: no movement in first or last observation window')
    return dict(executable_sha256=digest(program), config_sha256=digest(cfg),
                rom_sha256=digest(args.rom), ramtop=hex(ramtop), samples=len(bases),
                flips=sum(flips), emulated_seconds=round(seconds, 3),
                flips_per_second=round(sum(flips) / seconds, 2))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path, help='installation avec DOOMU.WAD et DEFAULT.CFG (flèche droite = tourner)')
    parser.add_argument('accel', type=Path, help='archive officielle BM201_accel.zip')
    parser.add_argument('output', type=Path, help='nouveau répertoire de résultats')
    parser.add_argument('--neo', type=Path, default=ROOT / 'build/neost-headless')
    parser.add_argument('--rom', type=Path, default=ROOT / 'roms/etos512us.img')
    parser.add_argument('--frames', type=int, default=1800)
    args = parser.parse_args()
    args.game, args.output = args.game.resolve(), args.output.resolve()
    if args.game in (args.output, *args.output.parents) or args.frames < 600:
        parser.error('use an output directory outside the game and at least 600 frames')
    args.output.mkdir(parents=True, exist_ok=False)
    results = {}
    for name, exe in [('stock', None), ('dfb1-cpu', 'badmood.tos'), ('dfb1-dsp', 'bmdsp56k.tos')]:
        results[name] = measure(args, name, exe)
        print(name, results[name], flush=True)
        (args.output / 'results.json').write_text(json.dumps(results, indent=2) + '\n')


if __name__ == '__main__':
    main()
