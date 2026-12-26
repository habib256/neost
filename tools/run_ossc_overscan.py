#!/usr/bin/env python3
"""Bordures visibles d'après l'OSSC d'ae.dhs.nu, STfm WS1..4 et STE, bordures horizontales et verticales."""
import argparse
from collections import Counter
import os
import re
import struct
from pathlib import Path

from PIL import Image, ImageChops

import run_timing_oracle as timing
from timing_extended import Assembler
from make_usatan_test import build_floppy

OUT = timing.ROOT / 'tests/out/ossc_overscan'
# [A] Mesures graphiques, en pixels ST-LOW, https://ae.dhs.nu/hatari_overscan/
CASES = [('st', 1, 51, 42), ('st', 2, 48, 41), ('st', 3, 51, 42),
         ('st', 4, 49, 41), ('ste', 0, 51, 40)]


def cartridge(line_bytes):
    a = Assembler()
    a.w(0x46fc, 0x2700, 0x2e7c); a.long(0x10000)
    a.byte(0x820a, 2); a.byte(0x8260, 0)
    a.byte(0x8201, 2); a.byte(0x8203, 0)
    a.vector(0x70, 'vbl')
    a.w(0x207c); a.long(0x20000)
    horizontal_pattern(a, line_bytes)
    return a.finish()[0]


def horizontal_pattern(a, line_bytes):
    a.word(0x8240, 0x070)
    for index in range(1, 15):
        a.word(0x8240 + 2 * index, 0x700)
    a.word(0x825e, 0x777)
    a.w(0x223c); a.long(0xffff7fff)
    a.w(0x303c, 16000)  # motif vertical à pas de 16 pixels
    a.label('fill'); a.w(0x20c1); a.branch(0x51c8, 'fill')
    a.w(0x7e02, 0x45f8, 0x8209)  # D7.b = 2, octet haut de D7.w = 0
    a.label('frame'); a.w(0x4e72, 0x2300, 0x46fc, 0x2700)
    a.label('sync'); a.w(0x1012); a.branch(0x6700, 'sync')
    a.w(0x7420, 0x9400, 0xe56e)  # calage compteur de make_stcpu_raster
    stabilized = line_bytes == 230
    a.w(*[0x4e71] * (75 if stabilized else 71))
    # Listing publié, chacune des huit lignes dure 512 cycles.
    writes = [(11 if stabilized else 13, 0x8260, 0x11c7, 0x31c7),
              (88 if stabilized else 90, 0x820a, 0x31c7, 0x11c7)]
    if stabilized:
        writes.append((11, 0x8260, 0x11c7, 0x31c7))
    for _ in range(8):
        for nops, reg, first, second in writes:
            a.w(*[0x4e71] * nops)
            a.w(first, reg, second, reg)
        if not stabilized:
            a.w(*[0x4e71] * 13)
    a.branch(0x6000, 'frame')
    a.label('vbl'); a.w(0x4e73)


def hardware_disk(vertical=False):
    # PRG indépendant de son adresse de chargement, lancé par le dossier AUTO.
    a = Assembler(base=0)
    a.code.clear()
    a.w(0x42a7, 0x3f3c, 0x0020, 0x4e41, 0x5c8f)  # GEMDOS Super(0)
    a.w(0x46fc, 0x2700)
    for address in (0xfa07, 0xfa09, 0xfa13, 0xfa15):
        a.byte(address, 0)  # la VBL seule doit réveiller STOP
    a.byte(0x820a, 2); a.byte(0x8260, 0)
    a.byte(0x820f, 0); a.byte(0x8265, 0)
    a.branch(0x41fa, 'irq' if vertical else 'vbl')  # lea handler(pc),a0
    a.w(0x21c8, 0x0070)
    if vertical:
        a.w(0x21c8, 0x0068)
    a.branch(0x41fa, 'screen')
    a.w(0x2008, 0x0680); a.long(255)
    a.w(0x0280); a.long(0xffffff00)
    a.w(0x2040)  # A0 = écran dans la BSS, aligné sur 256 octets
    a.w(0xe088, 0x11c0, 0x8203, 0xe088, 0x11c0, 0x8201)
    a.byte(0x820d, 0)
    if vertical:
        vertical_pattern(a, open_borders=True)
    else:
        horizontal_pattern(a, 224)
    a.label('screen')
    code, _ = a.finish()
    header = struct.pack('>HIIIIIIH', 0x601a, len(code), 0, 64004 + 255, 0, 0, 0, 1)
    return build_floppy(header + code, 'OSSCVERT' if vertical else 'OSSC224')


def vertical_cartridge(open_borders, marker=None):
    # Le test 3 de DHS publie les hauteurs et décrit des rasters HBL. Cette
    # cartouche indépendante ouvre les deux bords et marque la bande du haut.
    a = Assembler()
    a.w(0x46fc, 0x2700, 0x2e7c); a.long(0x10000)
    a.byte(0x820a, 2); a.byte(0x8260, 0)
    a.byte(0x8201, 2); a.byte(0x8203, 0)
    a.vector(0x68, 'irq'); a.vector(0x70, 'irq')
    a.w(0x207c); a.long(0x20000)
    vertical_pattern(a, open_borders, marker)
    return a.finish()[0]


def vertical_pattern(a, open_borders, marker=None):
    a.word(0x825e, 0x700 if marker is None else 0)
    a.w(0x72ff, 0x303c, 16000)
    a.label('fill'); a.w(0x20c1); a.branch(0x51c8, 'fill')
    a.label('frame'); a.w(0x4e72, 0x2300)  # STOP jusqu’à la VBL
    a.word(0x8240, 0x070 if marker is None else 0)
    def hbl(count):
        a.w(*([0x4e72, 0x2100] * count))
    hbl(29); a.word(0x8240, 0x007 if marker is None else 0)
    a.byte(0x820a, 0 if open_borders else 2)
    hbl(10); a.byte(0x820a, 2)
    # Le changement de palette dure une HBL et touche deux lignes successives.
    def stripe():
        a.word(0x825e, 0x700)
        hbl(1); a.word(0x825e, 0)
    if marker is not None and marker < 200:
        hbl(marker - 13); stripe(); hbl(232 - marker)
    else:
        hbl(220)
    a.byte(0x820a, 0 if open_borders else 2)
    hbl(8); a.byte(0x820a, 2)
    if marker is not None and marker >= 242:
        hbl(marker - 241); stripe()
    a.branch(0x6000, 'frame')
    a.label('irq'); a.w(0x4e73)


def check_vertical(machine, ws, open_borders=True):
    name = f'{machine}{ws}-vertical' + ('' if open_borders else '-closed')
    cart = OUT / f'{name}.bin'
    cart.write_bytes(vertical_cartridge(open_borders))
    ppm = OUT / f'{name}.ppm'
    log = OUT / f'{name}.log'
    timing.run([timing.NEOST, timing.ROM, '--machine', machine, '--mem', '1m',
                '--cart', cart, '--frames', '12', '--screenshot', ppm], log,
               dict(os.environ, NEOST_WS=str(ws), NEOST_FRAMING_DIAG='1'))
    with Image.open(ppm) as picture:
        if picture.size != (416, 285):
            raise ValueError(f'{name}: unexpected frame {picture.size}')
        column = [picture.getpixel((208, y)) for y in range(picture.height)]
    green, blue, red = (0, 238, 0), (0, 0, 238), (238, 0, 0)
    first, end = (9, 283) if open_borders else (38, 238)
    top = column[:9]
    # Les deux dernières lignes (308 et 309) sont sous VBLANK, donc noires : [B] ST-4081 feuille 30, porte PU008, et
    # schémas cités dans Shifter::renderGlueFrame. ⚠ La page DHS y voit la couleur de fond, mais « we will
    # assume is right » : son OSSC coupait l'image avant (docs/HARDWARE_SOURCES.md). Tranché par OSSCVERT.ST.
    last = 283
    ok = (set(top) == {green, blue} and top == [green] * top.count(green) + [blue] * top.count(blue)
          and column[9:first] == [blue] * (first - 9)
          and column[first:end] == [red] * (end - first) and column[end:last] == [blue] * (last - end)
          and column[last:] == [(0, 0, 0)] * 2)
    last_frame = [line for line in log.read_text().splitlines() if line.startswith('[frm]')][-1]
    view = ' -> top=0 h=285 ' if open_borders else ' -> top=38 h=200 '
    ok &= 'act=38+200' in last_frame and view in last_frame
    print(f'{name}: {first} background rows above, {column.count(red)} graphics, '
          f'{last - end} background rows below, 2 blanked: {"OK" if ok else "FAIL"}')
    return ok


def check_framing(marker, top, height):
    name = f'ste-framing-{marker}'
    cart, log, ppm = (OUT / f'{name}.{ext}' for ext in ('bin', 'log', 'ppm'))
    cart.write_bytes(vertical_cartridge(True, marker))
    timing.run([timing.NEOST, timing.ROM, '--machine', 'ste', '--mem', '1m',
                '--cart', cart, '--frames', '12', '--screenshot', ppm], log,
               dict(os.environ, NEOST_FRAMING_DIAG='1'))
    with Image.open(ppm) as picture:
        bounds = picture.getbbox()
    last = [line for line in log.read_text().splitlines() if line.startswith('[frm]')][-1]
    ok = bounds == (48, marker, 368, marker + 2) and f' -> top={top} h={height} w=320 ' in last
    print(f'{name}: {bounds} {last}: {"OK" if ok else "FAIL"}')
    return ok


def capture(machine, ws, line_bytes, pan):
    OUT.mkdir(parents=True, exist_ok=True)
    name = f'{machine}{ws}-{line_bytes}-{pan}'
    cart = OUT / f'{name}.bin'
    cart.write_bytes(cartridge(line_bytes))
    log = OUT / f'{name}.log'
    ppm = OUT / f'{name}.ppm'
    env = dict(os.environ, NEOST_RENDER_TRACE='0', NEOST_RENDER_ALL='1', NEOST_WS=str(ws))
    env['NEOST_RENDER_PAN'] = pan
    timing.run([timing.NEOST, timing.ROM, '--machine', machine, '--mem', '1m',
                '--cart', cart, '--frames', '12', '--screenshot', ppm], log, env)
    return log, ppm


def extended_capture(machine, ws, line_bytes):
    images = []
    for pan in ('left', 'center', 'right'):
        log, ppm = capture(machine, ws, line_bytes, pan)
        last = log.read_text().rsplit('[render f', 1)[-1]
        lines = [int(n) for n in re.findall(rf'^  sl(\d+) .* gbytes={line_bytes}$', last, re.M)]
        if len(lines) != 8 or lines != list(range(lines[0], lines[0] + 8)):
            raise ValueError(f'{log}: expected eight {line_bytes}-byte lines')
        with Image.open(ppm) as picture:
            images.append(picture.convert('RGB'))
    left, center, right = images
    w, h = center.size
    if w != 416 or left.size != center.size or right.size != center.size:
        raise ValueError('unexpected capture dimensions')
    for first, second in zip(images, images[1:]):
        if ImageChops.difference(first.crop((8, 0, w, h)),
                                 second.crop((0, 0, w - 8, h))).getbbox():
            raise ValueError(f'{machine} WS{ws}: captures disagree in the overlap')
    picture = Image.new('RGB', (w + 16, h))
    picture.paste(left)
    picture.paste(center, (8, 0))
    picture.paste(right, (16, 0))
    picture.save(OUT / f'{machine}{ws}-{line_bytes}-extended.png')
    return picture


def geometry(picture):
    rows = []
    wide_rows = []
    for y in range(picture.height):
        stripe = picture.crop((0, y, picture.width, y + 1))
        # Le rouge est présent dans tout le graphique, absent du fond vert et du noir.
        span = stripe.getchannel('R').getbbox()
        if span:
            if span[2] - span[0] > 320:
                wide_rows.append(y)
            markers = [x for x in range(128, 144)
                       if stripe.getpixel((x, 0))[1] == 0]
            if len(markers) != 1:
                raise ValueError(f'line {y}: missing or ambiguous phase marker')
            lit = stripe.getbbox()
            rows.append((span[0], span[2], markers[0], lit[0], lit[2]))
    groups = Counter(rows).most_common()
    if len(groups) != 2:
        raise ValueError(f'expected two line geometries, got {groups}')
    normal, wide = groups
    (left, right, phase, _, _), ordinary = normal
    (start, end, shifted, lit_start, lit_end), extended = wide
    if ordinary != 192 or extended != 8 or right - left != 320:
        raise ValueError(f'unexpected geometry: {normal}, {wide}')
    # Le motif se répète après 16 px. Employer les représentants du relevé : −4 et +8.
    displacement = (shifted - phase + 7) % 16 - 7
    if len(wide_rows) != 8 or wide_rows != list(range(wide_rows[0], wide_rows[0] + 8)):
        raise ValueError(f'expected eight consecutive wide rows, got {wide_rows}')
    # La sonde place une ligne ST-LOW entre la dernière ligne de fond et la
    # première ligne élargie. Mesurer aussi la plage verte sur la ligne de fond.
    y = wide_rows[0] - 2
    if y < 0:
        raise ValueError('missing background row above overscan')
    stripe = picture.crop((0, y, picture.width, y + 1))
    lit = stripe.getchannel('G').getbbox()
    if not lit or stripe.getchannel('R').getbbox() or stripe.getchannel('B').getbbox():
        raise ValueError(f'line {y}: expected a green background on black')
    return (left - start, end - right, displacement, left - lit_start, lit_end - right,
            left - lit[0], lit[2] - right)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--strict', action='store_true', help='require all hardware measurements (default)')
    outputs = parser.add_mutually_exclusive_group()
    outputs.add_argument('--hardware-disk', type=Path, metavar='IMAGE.ST',
                        help='write the PAL STE 224-byte AUTO probe and exit')
    outputs.add_argument('--hardware-vertical-disk', type=Path, metavar='IMAGE.ST',
                         help='write the PAL STE vertical overscan AUTO probe and exit')
    args = parser.parse_args()
    disk = args.hardware_disk or args.hardware_vertical_disk
    if disk:
        disk.write_bytes(hardware_disk(vertical=bool(args.hardware_vertical_disk)))
        return 0
    ok = True
    for machine, ws, width, left, right in (
            [(m, w, 230, l, r) for m, w, l, r in CASES] + [('ste', 0, 224, 40, 49)]):
        actual = geometry(extended_capture(machine, ws, width))
        expected = (left, right, -4 if width == 230 else 8)
        match = actual[:3] == expected
        if width == 224:
            # DHS donne deux lectures du même essai. Les valeurs intermédiaires
            # ne sont attestées par aucune des deux sources.
            left_consistent = actual[3] in (48, 51)
            print(f'  Left background: {actual[3]} px; DHS text 48, drawing 51 '
                  f'({"unresolved" if left_consistent else "outside both readings"})')
            match &= left_consistent
        else:
            match &= actual[3] == left
        if machine == 'ste':
            match &= actual[4] == 49
        if width == 230:
            # Cibles de régression du rendu ; le relevé droit STfm est approximatif.
            background_right = (49, 51, 55, 53, 54)[ws]
            match &= actual[5:] == (left, background_right)
        print(f'{machine} WS{ws} {width} bytes: graphics {actual[:2]} (OSSC {expected[:2]}), '
              f'phase {actual[2]} mod 16, lit {actual[3:5]}, background above {actual[5:]}: {"OK" if match else "FAIL"}')
        ok &= match
    for machine, ws, _, _ in CASES:
        ok &= check_vertical(machine, ws)
        if machine == 'ste' or ws == 1:
            ok &= check_vertical(machine, ws, open_borders=False)
    # Zone active, score débordant, dernière ligne de chaque marge et première au-delà.
    for case in [(38, 38, 200), (34, 30, 208), (30, 30, 208), (29, 9, 229),
                 (244, 38, 208), (245, 38, 247)]:
        ok &= check_framing(*case)
    return 0 if ok else 1


if __name__ == '__main__':
    raise SystemExit(main())
