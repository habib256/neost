"""Paysage original NeoST, au format MFDB natif de XaAES (mots 00RRGGBB)."""

from math import cos, exp, pi, sin, sqrt
from random import Random
from pathlib import Path


def rgb(value):
    return tuple(bytes.fromhex(value))


def mix(a, b, t):
    return tuple(round(x + (y - x) * t) for x, y in zip(a, b))


def palette(stops):
    return [mix(a, b, i / 256) for a, b in zip(stops, stops[1:]) for i in range(256)] + [stops[-1]]


def landscape(width, height, theme):
    """Crépuscule, reliefs et reflet. La partie haute gauche reste libre pour les icônes."""
    ocean = theme == "ocean"
    sky = palette(list(map(rgb, ("081831", "103764", "287c9c", "a6e2d5") if ocean else
                           ("141423", "38304b", "965675", "fbae86"))))
    sun = rgb("fff6cd" if ocean else "ffebc5")
    ink = rgb("05172b" if ocean else "161323")
    mist = rgb("83dcd4" if ocean else "f4a680")
    rng = Random(68040)
    data = bytearray(width * height * 4)
    horizon = int(height * .64)
    cx, cy, radius = .706 * width, .395 * height, .093 * height

    def span(y, left, right, color):
        start = (y * width + left) * 4
        data[start:start + (right-left)*4] = bytes((0, *color)) * (right-left)

    # La faible lueur autour du disque s'estompe dans le bleu de la nuit.
    falloff = [exp(-((x - cx) / (.27 * height)) ** 2) for x in range(width)]
    for y in range(horizon):
        base = sky[round((len(sky)-1) * y / horizon)]
        glow = .52 * exp(-((y - cy) / (.25 * height)) ** 2)
        strip = palette([base, sun])
        row = b"".join(bytes((0, *strip[round(256 * glow * gain)])) for gain in falloff)
        data[y*width*4:(y+1)*width*4] = row
        if abs(y-cy) < radius:
            dx = sqrt(radius**2 - (y-cy)**2)
            span(y, round(cx-dx), round(cx+dx), sun)

    for _ in range(width // 5):
        x, y = rng.randrange(2, width-2), rng.randrange(2, round(cy))
        if (x-cx)**2 + (y-cy)**2 < (radius * 1.15)**2:
            continue
        light = rng.random() ** 3 * (1 - y / cy)
        color = mix(sky[int(y / horizon * 768)], sun, .1 + light * .85)
        if light > .65:
            for dy in (-1, 1):
                span(y+dy, x, x+1, color)
            span(y, x-1, x+2, color)
        else:
            span(y, x, x+1, color)

    # Le lac et les reflets précèdent les premiers plans.
    for y in range(horizon, height):
        t = (y - horizon) / (height - horizon)
        water = mix(ink, mist, (.66 + rng.uniform(-.04, .04)) * (1 - t)**2)
        span(y, 0, width, water)
        for _ in range(4):
            x = rng.randrange(width)
            length = round(width * rng.uniform(.002, .024) * (1+t))
            span(y, x, min(x + length, width), mix(water, mist, rng.random() * .16))
        if rng.random() * 1.2 < 1-t:
            x = int(cx + rng.gauss(0, width * (.018 + .047*t)))
            dx = rng.randint(2, max(3, round(width * .043)))
            if dx < x < width-dx:
                span(y, x-dx, x+dx, mix(water, sun, (.4 + rng.random() * .5) * (1-t)))

    # Des crêtes irrégulières se découpent sur plusieurs plans de brume.
    for k in range(6):
        end = horizon + int(height * .014 * k)
        shade = mix(mist, ink, .40 + .118 * k)
        phase = [rng.random() * 2 * pi for _ in range(8)]
        for x in range(width):
            u = x / width
            relief = sum(sin(u * 15 * 2**j + phase[j]) * .044 * .56**j for j in range(8))
            relief += .21 * abs(u - .71) + .05 * cos(9*u+k) - .053 * k + .14
            top = max(0, int(end - height * relief))
            for y in range(top, end):
                off = (y * width + x) * 4
                data[off:off+4] = bytes((0, *shade))
    return data


def relative_path(width: int, height: int) -> Path:
    # FreeMiNT, xaaes/src.km/render_obj.c, make_bkg_img_path et do_bkg_img.
    return Path("xaaes") / f"{width}{height}.32" / "xa_form.mfd"


def write(system: Path, width: int, height: int, theme: str):
    path = system / relative_path(width, height)
    path.parent.mkdir(exist_ok=True)
    path.write_bytes(landscape(width, height, theme))
