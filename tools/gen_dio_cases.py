#!/usr/bin/env python3
"""Tables de Dio (68000 d'un STE réel) → tests/dio_ste_cases.inc, lu par tests/dio_ste_logic.cpp.

Sources : fils Atari-Forum t16240 (25 mars 2009, p142298) et t24770 (18 mars 2013, p228066 à p228069),
transcrits dans extern/datasheets/atari-forum/{21-68000,33-Dio}, hors Git. Le mot d'instruction assemblé
ici est comparé à l'IR publié par Dio pour chaque faute : un désaccord arrête la génération.
"""
import argparse
import csv
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ROOT / 'extern/datasheets/atari-forum'
OUT = ROOT / 'tests/dio_ste_cases.inc'

W_ADDR, L_ADDR = 0x2000, 0x3000          # opérandes absolus sans faute
MODES = {'Dn': (0, 0), 'An': (1, 0), '(A)': (2, 0), '(A)+': (3, 0), '-(A)': (4, 0), '$(A)': (5, 0), 'I(A)': (6, 0),
         '.W': (7, 0), '.L': (7, 1), '$(P)': (7, 2), 'I(P)': (7, 3), '#': (7, 4)}


def ea(column, size, absolute=None, pcodd=False, reg=0):
    """(mode, registre, mots d'extension) de la colonne ; l'adresse absolue peut être fautive."""
    mode, r = MODES[column]
    if mode < 7:
        r = reg
    ext = {'$(A)': [2], 'I(A)': [0x0002], '$(P)': [6 + pcodd], 'I(P)': [0x0006 + pcodd]}.get(column, [])
    if column == '.W':
        ext = [(W_ADDR if absolute is None else absolute) & 0xFFFF]
    if column == '.L':
        a = L_ADDR if absolute is None else absolute
        ext = [a >> 16, a & 0xFFFF]
    if column == '#':
        ext = [0, 1] if size == 'l' else [1]
    return mode, r, ext


def assemble(label, column, dest_abs=None, **kw):
    """Mots de l'instruction, ou None si Dio ne donne pas de quoi la reconstruire."""
    name, _, ops = label.partition(' ')
    base, _, size = name.partition('.')
    ops = ops.strip()
    sz = {'b': 0, 'w': 1, 'l': 2}.get(size, 1)
    if '*' in ops and ops != '*,*':
        mode, reg, ext = ea(column, size, **kw)
        field = mode << 3 | reg
    imm = [0, 1] if size == 'l' else [1]
    arith = {'add': 0xD000, 'sub': 0x9000, 'and': 0xC000, 'or': 0x8000, 'cmp': 0xB000, 'eor': 0xB000}
    immediate = {'add': 0x0600, 'sub': 0x0400, 'and': 0x0200, 'or': 0x0000, 'cmp': 0x0C00, 'eor': 0x0A00}
    shifts = {'as': 0, 'ls': 1, 'rox': 2, 'ro': 3}
    if ops == '*,*':
        pre = 0 if column == 'Dn' else 8
        op = {'addx': 0xD100 | sz << 6, 'subx': 0x9100 | sz << 6, 'abcd': 0xC100, 'sbcd': 0x8100}[base]
        return [op | 1 << 9 | pre | 0] if pre else [op | 1 << 9]
    if base == 'cmpm':
        return [0xB308 | sz << 6]
    if base in arith and ops == '*,d0':
        return [arith[base] | sz << 6 | field, *ext]
    if base in arith and ops == 'd0,*':
        return [arith[base] | 0x100 | sz << 6 | field, *ext]
    if base in immediate and ops == '#1,*':
        return [immediate[base] | sz << 6 | field, *imm, *ext]
    if base in ('adda', 'suba', 'cmpa'):
        return [arith[base[:3]] | 1 << 9 | (0x1C0 if size == 'l' else 0x0C0) | field, *ext]
    if base in ('addq', 'subq'):
        return [0x5000 | 1 << 9 | (base == 'subq') << 8 | sz << 6 | field, *ext]
    if base in ('clr', 'neg', 'negx', 'not', 'tst'):
        return [{'negx': 0x4000, 'clr': 0x4200, 'neg': 0x4400, 'not': 0x4600, 'tst': 0x4A00}[base] | sz << 6 | field, *ext]
    if base in ('btst', 'bchg', 'bclr', 'bset'):
        n = ('btst', 'bchg', 'bclr', 'bset').index(base) << 6
        return [0x0100 | n | field, *ext] if ops == 'd0,*' else [0x0800 | n | field, 1, *ext]
    for stem, kind in shifts.items():
        if base in (stem + 'l', stem + 'r'):
            left = base.endswith('l')
            if ops == '#1,*' and column != 'Dn':
                return [0xE0C0 | kind << 9 | left << 8 | field, *ext]
            count, by_reg = {'#1,*': (1, 0), '#7,d0': (7, 0), 'd0,d0': (0, 1)}[ops]
            return [0xE000 | count << 9 | left << 8 | sz << 6 | by_reg << 5 | kind << 3]
    if base in ('mulu', 'muls'):
        return [(0xC0C0 if base == 'mulu' else 0xC1C0) | field, *ext]
    if base in ('nbcd', 'tas', 'st', 'pea'):
        return [{'nbcd': 0x4800, 'tas': 0x4AC0, 'st': 0x50C0, 'pea': 0x4840}[base] | field, *ext]
    if base == 'lea':
        return [0x43C0 | field, *ext]
    if base == 'move' and ops == 'sr,*':
        return [0x40C0 | field, *ext]
    if base == 'move' and ops == '*,ccr':
        return [0x44C0 | field, *ext]
    if base == 'move' and ops.startswith('*,'):
        dest = ops[2:]
        low = {'$200.w': 0x200, 'W': W_ADDR}.get(dest, 0)
        long = {'$200.l': 0x200, 'scratchpad': L_ADDR, 'L': L_ADDR}.get(dest, 0)
        if dest_abs is not None:
            low = long = dest_abs
        dreg, dmode, dext = {'d0': (0, 0, []), 'a1': (1, 1, []), '(a1)': (1, 2, []), '(a1)+': (1, 3, []), '-(a1)': (1, 4, []),
                             '24(a1)': (1, 5, [24]), '2(a1)': (1, 5, [2]), '20(a1,d0.w)': (1, 6, [20]),
                             '20(a1,d0.l)': (1, 6, [0x0814]), '2(a1,d0)': (1, 6, [2]),
                             '$200.w': (0, 7, [low & 0xFFFF]), 'W': (0, 7, [low & 0xFFFF]),
                             '$200.l': (1, 7, [long >> 16, long & 0xFFFF]), 'scratchpad': (1, 7, [long >> 16, long & 0xFFFF]),
                             'L': (1, 7, [long >> 16, long & 0xFFFF])}[dest]
        return [(0x2000 if size == 'l' else 0x3000) | dreg << 9 | dmode << 6 | field, *ext, *dext]
    if base == 'movem':
        load = ops.startswith('*')
        mask = 0xF000 if column == '-(A)' else 0x000F
        return [0x4880 | load << 10 | (size == 'l') << 6 | field, mask, *ext]
    fixed = {'movep.w d0,4(a1)': [0x0189, 4], 'movep.l d0,4(a1)': [0x01C9, 4], 'movep.w 4(a0),d0': [0x0108, 4],
             'movep.l 4(a0),d0': [0x0148, 4], 'moveq #0,d0': [0x7000], 'exg d0,d1': [0xC141], 'swap d0': [0x4840],
             'ext.w d0': [0x4880], 'ext.l d0': [0x48C0], 'nop': [0x4E71], 'link a0,#4': [0x4E50, 4], 'unlk a0': [0x4E58],
             'andi #$2700,sr': [0x027C, 0x2700], 'ori #$2200,sr': [0x007C, 0x2200], 'eori #$0100,sr': [0x0A7C, 0x0100],
             'move.w #$2200,sr': [0x46FC, 0x2200]}
    return fixed.get(label)


def cpp(words):
    return f'{len(words)}, {{' + ', '.join(f'0x{w:04X}' for w in words) + '}'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='comparer au fichier versionné sans écrire')
    args = parser.parse_args()
    out = ['// Engendré par tools/gen_dio_cases.py : ne pas modifier à la main.',
           "// [A] Dio, STE réel. Durées et phases : Atari-Forum p142298, 25 mars 2009. Exceptions : p228066 à p228069, 18 mars 2013.",
           '']
    skipped = []
    out.append('const DioCycles kDioCycles[] = {')
    for row in csv.DictReader((SOURCES / '21-68000/cycles-phase.tsv').open(encoding='utf-8'), delimiter='\t'):
        label, column = row['instruction'], row['colonne_Dio']
        words = None if label.startswith(('mul', 'div')) else assemble(label, column)
        if words is None:
            skipped.append(f'{label} {column}')
            continue
        phase = row['phase_STE']
        out.append(f'    {{"{label}", "{column}", {cpp(words)}, {row["cycles_RAM"]}, {int("A" in phase)}, {int("L" in phase)}}},')
    out += ['};', '', 'const DioFault kDioFaults[] = {']
    bad = []
    for row in csv.DictReader((SOURCES / '33-Dio/exceptions.tsv').open(encoding='utf-8'), delimiter='\t'):
        label, column = row['instruction'], row['colonne_Dio']
        late, bus = row['phase'] == 'late', row['erreur'] == 'bus'
        pc_relative = column in ('$(P)', 'I(P)')
        fault = 0xFFFFA000 if bus else 0x2001            # adresses absolues fautives, au suffixe près
        dest = fault if late else None
        source = None if late else fault
        words = assemble(label, column, dest_abs=dest, absolute=source, pcodd=pc_relative and not late)
        if words is None or (bus and pc_relative and not late):
            skipped.append(f'{label} {column} ({row["erreur"]}, {row["phase"]})')
            continue
        ir = int(row['IR_hex'], 16)
        if words[0] != ir and ir != 0x4E71:
            bad.append(f'{label} {column} : {words[0]:04X}, Dio {ir:04X}')
        kind = row['type']
        out.append(f'    {{"{label}", "{column}", {cpp(words)}, {int(bus)}, {int(late)}, {row["cycles_STE"]}, {int(row["offset_PC_hex"], 16)}, '
                   f'{int(kind[0] == "R")}, {kind[2]}, 0x{ir:04X}}},')
    out += ['};', '']
    if bad:
        raise SystemExit('IR différent de celui de Dio :\n' + '\n'.join(bad))
    text = '\n'.join(out)
    print(f'{text.count(chr(10))} lignes, {len(skipped)} cases écartées')
    for s in skipped:
        print('  ', s)
    if args.check:
        return int(OUT.read_text(encoding='utf-8') != text)
    OUT.write_text(text, encoding='utf-8')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
