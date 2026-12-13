#!/usr/bin/env python3
# Révèle les cinq barres du logo NeoST à travers le Fuji Atari incliné.
# Les barres restent visibles en filigrane hors du masque, sur la dalle CRT.
#
# Sorties :
#   packaging/neost.png                              512×512 (.app via sips, AppImage)
#   packaging/android/app/src/main/res/mipmap-*/ic_launcher.png   48…192 px
#   web/shell.html                                   favicon 32×32 et logo 96×96 intégrés
#
# Régénérer : python3 packaging/make_icon.py  (nécessite Pillow et rsvg-convert).
from base64 import b64encode
from io import BytesIO
from pathlib import Path
import re
import subprocess

from PIL import Image, ImageChops, ImageDraw, ImageFilter

HERE = Path(__file__).resolve().parent
SS = 4                      # suréchantillonnage (anticrénelage des barres)
SIZE = 512                  # neost.png : 512 = plafond de linuxdeploy et du 256@2x macOS
W = SIZE * SS
RADIUS = int(W * 0.18)      # coins de la dalle

# Les cinq barres du SVG de la page (viewBox 0 0 64 42, stroke-width 6, bouts ronds).
BARS = [
    ((0xe8, 0x44, 0x3a), (12.1, 22), (9.5, 37)),
    ((0xf5, 0xa6, 0x23), (22.4, 14), (19.5, 31)),
    ((0xf8, 0xe7, 0x1c), (36.0, 4), (30.0, 39)),
    ((0x57, 0xd9, 0xa3), (45.4, 14), (42.5, 31)),
    ((0x4a, 0x90, 0xd9), (55.1, 22), (52.5, 37)),
]
STROKE = 6.0
# Boîte englobante du dessin (traits compris) dans le repère du SVG.
BX0, BY0, BX1, BY1 = 6.5, 1.0, 58.1, 42.0
BAR_WIDTH = 0.74

# Tracé du Fuji historique, extrait du logo de 1973.
# https://commons.wikimedia.org/wiki/File:AtariFuji.svg
FUJI_PATH = (
    "m0 21.653s3.154-0.355 5.612-2.384c2.339-1.93 3.185-3.592 3.77-5.476 "
    "0.584-1.885 0.671-6.419 0.671-7.764v-3.683h-1.455v1.365c-0.024 "
    "2.041-0.2 5.918-1.135 8.444-2.26 6.087-7.463 6.62-7.463 6.62z"
    "m24 0s-3.154-0.355-5.61-2.384c-2.342-1.93-3.187-3.592-3.772-5.476"
    "-0.583-1.885-0.671-6.419-0.671-7.764v-3.683h1.453l1e-3 1.365c0.024 "
    "2.041 0.202 5.918 1.138 8.444 2.258 6.087 7.46 6.62 7.46 6.62z"
    "m-13.341-19.305h2.685v19.306h-2.684z"
)


def fuji_exposure():
    # Même repère que les barres. Le cisaillement aligne le montant du Fuji
    # sur la barre jaune et les deux courbes traversent les barres extérieures.
    span = (BX1 - BX0) / BAR_WIDTH
    x = (BX0 + BX1 - span) / 2
    y = (BY0 + BY1 - span) / 2
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{SIZE * 2}" height="{SIZE * 2}" '
           f'viewBox="{x} {y} {span} {span}"><path d="{FUJI_PATH}" '
           'transform="translate(33 20.25) skewX(-9.73) scale(2.45 1.53) translate(-12 -12)"/></svg>')
    png = subprocess.run(["rsvg-convert"], input=svg.encode(), stdout=subprocess.PIPE, check=True).stdout
    with Image.open(BytesIO(png)) as image:
        shape = image.getchannel("A").resize((SIZE, SIZE), Image.Resampling.LANCZOS)
    return shape.point(lambda a: round(0.37 * 255 + 0.63 * a))


def tile_mask():
    m = Image.new("L", (W, W), 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, W - 1, W - 1], radius=RADIUS, fill=255)
    return m


def background():
    # Dégradé vertical sombre (bleu nuit → presque noir), comme le bezel de la page.
    top, bot = (40, 40, 56), (14, 14, 22)
    col = Image.new("RGB", (1, W))
    for y in range(W):
        t = y / (W - 1)
        col.putpixel((0, y), tuple(int(a + (b - a) * t) for a, b in zip(top, bot)))
    return col.resize((W, W)).convert("RGBA")


def bars_layer(scale, ox, oy):
    lay = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    r = STROKE * scale / 2
    for rgb, (x0, y0), (x1, y1) in BARS:
        p0 = (ox + x0 * scale, oy + y0 * scale)
        p1 = (ox + x1 * scale, oy + y1 * scale)
        d.line([p0, p1], fill=rgb + (255,), width=int(round(2 * r)))
        for cx, cy in (p0, p1):
            d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=rgb + (255,))
    return lay


def render_tile(bars):
    mask = tile_mask()
    img = background()

    # Halo : les barres floutées, éclaircies, sous les barres nettes (phosphore).
    glow = bars.filter(ImageFilter.GaussianBlur(W * 0.035))
    glow.putalpha(glow.getchannel("A").point(lambda a: int(a * 0.55)))
    img = Image.alpha_composite(img, glow)
    # Ombre portée légère, décalée vers le bas.
    shadow = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    shadow.putalpha(bars.getchannel("A").point(lambda a: int(a * 0.5)))
    shadow = ImageChops.offset(shadow, 0, int(W * 0.012)).filter(ImageFilter.GaussianBlur(W * 0.01))
    img = Image.alpha_composite(img, shadow)
    img = Image.alpha_composite(img, bars)

    # Scanlines : une ligne sombre toutes les 4 lignes de la taille finale.
    scan = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    sd = ImageDraw.Draw(scan)
    step = 4 * SS
    for y in range(0, W, step):
        sd.rectangle([0, y, W, y + SS - 1], fill=(0, 0, 0, 38))
    img = Image.alpha_composite(img, scan)

    # Reflet de verre en haut de la dalle, très discret.
    sheen = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    ImageDraw.Draw(sheen).ellipse([-W * 0.3, -W * 0.75, W * 1.3, W * 0.42], fill=(255, 255, 255, 18))
    img = Image.alpha_composite(img, sheen.filter(ImageFilter.GaussianBlur(W * 0.02)))

    # Liseré intérieur clair pour détacher la dalle sur un fond sombre.
    rim = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    ImageDraw.Draw(rim).rounded_rectangle([SS, SS, W - 1 - SS, W - 1 - SS], radius=RADIUS - SS,
                                          outline=(255, 255, 255, 34), width=3 * SS)
    img = Image.alpha_composite(img, rim)

    out = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    out.paste(img, (0, 0), mask)
    return out.resize((SIZE, SIZE), Image.Resampling.LANCZOS)


def update_web_icons(icon):
    shell = HERE.parent / "web/shell.html"
    html = shell.read_text(encoding="utf-8")
    for tag, attr, size in (('link rel="icon"', "href", 32), ('img class="neost-logo"', "src", 96)):
        png = BytesIO()
        icon.resize((size, size), Image.Resampling.LANCZOS).save(png, format="PNG", optimize=True)
        url = "data:image/png;base64," + b64encode(png.getvalue()).decode("ascii")
        html, count = re.subn(rf'(<{tag}[^>]* {attr}=")[^"]*"', rf'\g<1>{url}"', html)
        if count != 1:
            raise ValueError(f"{shell} : une balise {tag} attendue, {count} trouvée(s)")
    shell.write_text(html, encoding="utf-8")
    print("écrit :", shell)


def main():
    exposure = fuji_exposure()
    scale = W * BAR_WIDTH / (BX1 - BX0)
    ox = (W - (BX1 - BX0) * scale) / 2 - BX0 * scale
    oy = (W - (BY1 - BY0) * scale) / 2 - BY0 * scale
    full = render_tile(bars_layer(scale, ox, oy))
    blank = render_tile(Image.new("RGBA", (W, W)))
    big = Image.composite(full, blank, exposure)
    big.save(HERE / "neost.png", optimize=True)
    print("écrit :", HERE / "neost.png")

    res = HERE / "android/app/src/main/res"
    for dpi, px in (("mdpi", 48), ("hdpi", 72), ("xhdpi", 96), ("xxhdpi", 144), ("xxxhdpi", 192)):
        p = res / f"mipmap-{dpi}/ic_launcher.png"
        if p.parent.is_dir():
            big.resize((px, px), Image.Resampling.LANCZOS).save(p, optimize=True)
            print("écrit :", p)
    update_web_icons(big)


if __name__ == "__main__":
    main()
