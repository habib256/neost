#!/usr/bin/env python3
"""NemBench 2.1 : débits linéaires en ST-RAM sur deux modes RGB du Falcon et sur TT."""
import argparse
import re
import subprocess
import tempfile
import zipfile
from pathlib import Path

from run_coremark import HEADLESS, ROOT, launcher

ARCHIVE = ROOT / 'disks/etalons/nembench/TK505.ZIP'
# [A] Xerus (Falcon) et dexterslab et al. (TT), provenance dans le README de l'archive.
# L'auteur du programme compte des Mio/s. Xerus précise 640 × 400 RGB dans les deux modes.
CASES = {
    'falcon-mono': ('falcon', 0x01a8, (5.475, 6.660, 3.336)),
    'falcon-tc': ('falcon', 0x012c, (4.113, 4.983, 2.501)),
    'tt': ('tt', 2, (7.867, 7.867, 3.947)),
}


# Limites de non-régression avec la loi du retard tirée des captures de redpixel (2026-12-28,
# docs/BUS_FALCON_MESURES.md). Lecture et écriture tombent à 1,3 % du fer dans les deux modes. La copie
# s'en éloigne (3,212 et 2,566 avant) : une horloge de trop par MOVE.L (An)+,(An)+, que l'ancienne
# contention, trop faible, masquait. En mode strict seules les valeurs sur le fer font foi.
BASELINES = {
    'falcon-mono': (5.425, 6.673, 3.159),
    'falcon-tc': (4.161, 5.048, 2.402),
}


def within_tolerance(value, target, baseline=None):
    # Tout rapprochement du fer est recevable. De l'autre côté de la cible,
    # seule la marge de mesure subsiste.
    if baseline is None:
        baseline = target
    return min(target, baseline) * .98 <= value <= max(target, baseline) * 1.02


def run_video_benchmark(name, machine, expected, work, filename, program, *, fpu, disable_mmu=False, falcon_cpu=None):
    drive = work / name
    auto = drive / 'AUTO'
    auto.mkdir(parents=True)
    (drive / filename).write_bytes(program)
    # Confirmer le mode AU LANCEMENT, avant que NemBench ne chronomètre la RAM.
    # Le programme écrit sur la console TOS ; fixer le TT Shifter en ST haute
    # (mot $0200), puis relire les bits de mode avant de lancer le chronomètre.
    if machine == 'tt':
        setup = [0x31fc, 0x0200, 0x8262, 0x1038, 0x8262, 0x0240, 7]
        opts = ['--tt-ram', '16m']
    else:
        # Démarrer avec une console EmuTOS utilisable. Réserver en ST-RAM un
        # écran physique aligné pour les deux géométries, garder la console logique.
        opts = ['--monitor', 'rgb', '--desk-mode', '0022']
        size = 640 * 400 * 2 + 255
        setup = [0x2f3c, size >> 16, size & 0xffff, 0x3f3c, 0x48, 0x4e41, 0x5c8f,
                 0x4a80, 0x6ffe,             # Malloc ; arrêt sans témoin si échec
                 0x0680, 0, 255, 0x0280, 0xffff, 0xff00,
                 0x3f3c, 0xffff, 0x3f3c, 0xffff, 0x2f00, 0x70ff, 0x2f00,
                 0x3f3c, 5, 0x4e4e, 0x4fef, 14,      # Setscreen(-1, écran, -1, -1)
                 0x3f3c, expected, 0x3f3c, 0x58, 0x4e4e, 0x588f,
                 0x3f3c, 0xffff, 0x3f3c, 0x58, 0x4e4e, 0x588f]  # Vsetmode(-1)
    setup += [0x31c0, 0x0600]  # move.w d0,$600.w
    if machine == 'falcon':
        # Témoin du VIDEL lui-même : mots lus par ligne et mode vertical.
        setup += [0x31f8, 0x8210, 0x0602, 0x31f8, 0x82c2, 0x0604]
    if disable_mmu:
        # Le port DSP est accédé en $FFFFA2xx. Sans tables de pages,
        # TT1 doit encore interdire sa mise en cache (granularité de 16 Mio).
        setup += [0x2f3c, 0xff00, 0x8507, 0x204f, 0xf010, 0x0c00,  # pmove (a0),tt1
                  0x4290, 0xf010, 0x4000, 0x588f]                  # clr.l (a0) ; pmove (a0),tc
    (auto / 'JUDGE.PRG').write_bytes(launcher(setup, ('C:\\' + filename).encode('ascii')))
    mode = work / f'{name}.mode'
    console = work / f'{name}.txt'
    cmd = [HEADLESS, ROOT / 'roms/etos512us.img', '--machine', machine, '--mem', '4m',
           *(['--falcon-cpu', falcon_cpu] if falcon_cpu else []),
           *(['--fpu'] if fpu else []), '--no-disk', *opts, '--gemdos', drive, '--console-log', console,
           '--dump-at', '2500', '600', '6' if machine == 'falcon' else '2', mode,
           *(['--inspect-at', '3000', 'mmu'] if disable_mmu else []), '--frames', '14000']
    r = subprocess.run(cmd, capture_output=True, timeout=600)
    if r.returncode or b'CPU halted' in r.stderr:
        raise ValueError(f'{name}: headless failed: {r.stderr[-800:]}')
    if disable_mmu and b'TC=00000000  translation disabled' not in r.stdout:
        raise ValueError(f'{name}: MMU still active or missing inspection')
    regs = mode.read_bytes()
    actual = int.from_bytes(regs[:2], 'big')
    if actual != expected:
        raise ValueError(f'{name}: video mode {actual:04x}, expected {expected:04x}')
    if machine == 'falcon':
        words, vmd = int.from_bytes(regs[2:4], 'big'), int.from_bytes(regs[4:6], 'big')
        if words != (640 if expected == 0x012c else 40) or vmd & 3 != 2:
            raise ValueError(f'{name}: VIDEL line width {words} words, VMD {vmd:04x}')
    return console.read_text(encoding='latin-1')


def measure(name, machine, expected, work):
    with zipfile.ZipFile(ARCHIVE) as archive:
        program = archive.read('TK505/UTILS/PROFILER/NEMBENCH.PRG')
    text = run_video_benchmark(name, machine, expected, work, 'NEMBENCH.PRG', program, fpu=True)
    rates = re.findall(r'Linear 32bit (read|write|copy) \(ST-Ram\)\s*->\s*([\d.]+) MByte/sec', text)
    if 'Testing is complete!' not in text or [op for op, _ in rates] != ['read', 'write', 'copy']:
        raise ValueError(f'{name}: incomplete NemBench output: {text[-1200:]}')
    return tuple(float(rate) for _, rate in rates)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--strict', action='store_true', help='fail outside 2%% of the published rates')
    parser.add_argument('--only', choices=CASES)
    args = parser.parse_args()
    observed = {}
    ok = True
    with tempfile.TemporaryDirectory(prefix='neost-nembench-') as tmp:
        for name, (machine, mode, reference) in CASES.items():
            if args.only and args.only != name:
                continue
            observed[name] = measure(name, machine, mode, Path(tmp))
            limits = reference if args.strict else BASELINES.get(name, reference)
            for op, rate, target, limit in zip(('read', 'write', 'copy'), observed[name], reference, limits):
                delta = rate / target - 1
                print(f'{name} {op}: {rate:.3f} MiB/s, hardware {target:.3f} ({delta:+.1%})')
                ok &= within_tolerance(rate, target, limit)
    if 'falcon-mono' in observed and 'falcon-tc' in observed:
        for i, op in enumerate(('read', 'write', 'copy')):
            ratio = observed['falcon-tc'][i] / observed['falcon-mono'][i]
            target = CASES['falcon-tc'][2][i] / CASES['falcon-mono'][2][i]
            print(f'True Color / monochrome {op}: {ratio:.3f}, hardware {target:.3f}')
            limit = BASELINES['falcon-tc'][i] / BASELINES['falcon-mono'][i]
            ok &= within_tolerance(ratio, target, None if args.strict else limit)
    return 0 if ok else 1


if __name__ == '__main__':
    raise SystemExit(main())
