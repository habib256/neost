#!/usr/bin/env python3
"""DSPBench 3.0a ou 3.0b sur Falcon030 de série en RGB monochrome."""
import argparse
import hashlib
import re
import tempfile
import zipfile
from pathlib import Path

from run_nembench import run_video_benchmark, within_tolerance


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path, help='dspb300b.zip (ou dspb300a.zip pour les anciens relevés)')
    parser.add_argument('--strict', action='store_true', help='require both rates within 2%% of hardware')
    parser.add_argument('--no-mmu', action='store_true', help='disable 68030 address translation for the test')
    parser.add_argument('--falcon-cpu', choices=('68030', 'dfb1'), default='68030')
    args = parser.parse_args()
    if args.strict and args.falcon_cpu == 'dfb1':
        parser.error('the strict hardware rates apply to the stock Falcon only')
    versions = {
        '83796d76b2217930c2529b649d0bcfdb2bae25d3335a18bfb46c1dc6092ee4e0': '3.0a',
        'cf5c05dfd2f564172d7319b6c403e87b37a1208dfe1ea5115470101eae1c362e': '3.0b',
    }
    version = versions.get(hashlib.sha256(args.archive.read_bytes()).hexdigest())
    if version is None:
        parser.error('expected a published DSPBench 3.0a or 3.0b archive')
    with zipfile.ZipFile(args.archive) as archive:
        program = archive.read('dspbench.tos')
    with tempfile.TemporaryDirectory(prefix='neost-dspbench-') as tmp:
        text = run_video_benchmark('falcon-mono', 'falcon', 0x01a8, Path(tmp),
                                   'DSPBENCH.TOS', program, fpu=False, disable_mmu=args.no_mmu, falcon_cpu=args.falcon_cpu)
    print(text.strip())
    if f'DSPBench v{version}' not in text or 'Testing is complete!' not in text:
        raise ValueError('incomplete DSPBench run')
    if args.falcon_cpu == 'dfb1':
        if not all(token in text for token in ('march OK', 'RXDF/CPU interrupts triggered OK',
                                               'TXDF/CPU interrupts triggered OK')):
            raise ValueError('missing integrity or host interrupt confirmation')
        return 0
    ok = True
    # 'TX' à 2,278 : écart connu de -2,8 %, que --strict refuse. Un flux plus rapide perd un mot dans Warum
    # (docs/FALCON_BRINGUP.md § Port hôte vu du 68030 ; relevés : docs/archive/PERFORMANCE_PORT_DSP_2026-12.md
    # § Flux séquentiel de mots vers le DSP).
    for direction, hardware, baseline in [('TX', 2.343, 2.278), ('RX', 2.758, 2.748)]:
        match = re.search(rf'{direction} \(\s*16b/words\s*\)\s*->\s*([\d.]+) MB/sec', text)
        if not match:
            raise ValueError(f'missing {direction} word rate')
        rate = float(match[1])
        print(f'{direction} words: {rate:.3f} MB/s, hardware {hardware:.3f} ({rate/hardware-1:+.1%})')
        ok &= within_tolerance(rate, hardware, None if args.strict else baseline)
    return 0 if ok else 1


if __name__ == '__main__':
    raise SystemExit(main())
