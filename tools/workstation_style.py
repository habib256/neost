"""Ressources de présentation XaAES et TeraDesk pour NeoST Workstation."""

from pathlib import Path
from struct import pack, pack_into, unpack_from


def desktop_settings(path: Path, width: int, height: int) -> None:
    """Installe une disposition TeraDesk à fond transparent pour XaAES."""
    # La grille conserve des cellules utilisables aux deux tailles de bureau.
    cell_w = max(74, min(84, 84 * width // 1920))
    cell_h = max(62, min(74, 74 * height // 1080))
    icons = (
        ("HARD@DISC", "System", 1, 2, 0, 0),
        ("MINT@FOLDER", "MiNT", 1, 20, 0, 1),
        ("REMOVABLE", "Host@Files", 1, 15, 0, 2),
        ("FLOPPY", "Floppy@A", 1, 0, 0, 4),
        ("FLOPPY", "Floppy@B", 1, 1, 0, 5),
        ("TRASH", "Trash", 2, 0, 0, max(6, (height - 32) // cell_h - 2)),
    )
    lines = [
        "TeraDesk-inf", "", "options=", "{", "\tinfv=0x0400", "\tdial=0x0001",
        "\tpref=0x101F", "\tattr=0x0014", "\tflds=0x001F", "\tdpat=0",
        "\tdcol=0", "\twpat=7", "\twcol=0", "}", "", "shortcuts=", "{",
    ]
    for action, key in (("open", "O"), ("show", "I"), ("srch", "F"), ("prin", "P"),
                        ("sela", "A"), ("quit", "Q"), ("cycl", "W"), ("svop", "S"), ("dele", "\x7f")):
        lines.append(f"\t{action}=0x{0x0200 | ord(key):04X}")
    lines.extend(("}", "", "filetypes=", "{"))
    # En présence de l’INF, TeraDesk n’initialise plus ces listes par défaut.
    for extension in ("*", "*.*", "*.PRG", "*.APP", "*.GTP", "*.TOS", "*.TTP", "*.ACC", "*.TXT", "*.IMG"):
        lines.extend(("\tftype=", "\t{", f"\t\tmask={extension}", "\t}"))
    lines.extend(("}", "", "apptypes=", "{"))
    for extension, kind, flags in (("PRG", 0, "2001"), ("APP", 0, "2001"),
                                   ("GTP", 1, "2001"), ("TOS", 3, "2000"),
                                   ("TTP", 4, "2000"), ("ACC", 2, "2000")):
        lines.extend(("\tptype=", "\t{", f"\t\tname=*.{extension}", f"\t\tappt={kind}",
                      f"\t\tflag=0x{flags}", "\t}"))
    lines.extend(("}", "", "deskicons=", "{", "\txoff=20", "\tyoff=16", f"\ticonw={cell_w}",
                  f"\ticonh={cell_h}"))
    for name, label, kind, drive, x, y in icons:
        lines.extend(("\ticon=", "\t{", f"\t\tname={name}", f"\t\tlabl={label}",
                      f"\t\ttype={kind}", f"\t\tdriv={drive}", f"\t\txpos={x}",
                      f"\t\typos={y}", "\t}"))
    lines.extend(("}", "", "end", ""))
    path.write_text("\n".join(lines), encoding="ascii")


# Les indices >= 16 coïncident entre la palette VDI et les données de l’icône.
FIRST_PEN = 32
ICON_COLORS = {
    "ocean": ("172F44", "356B81", "4595AA", "73B9CC", "BADDE3", "EDF6F7", "FFC674"),
    "graphite": ("252C3B", "505E75", "757E9E", "9FA9C6", "CFD7E8", "F2F4F9", "BC9BE1"),
}
TEXTURES = {
    "ocean": {
        "wtitle": ("C9E9ED", "8FBFCB"), "wtitleu": ("E1ECEF", "BACFD6"),
        "exterior": ("EFF6F7", "C5D8DD"), "dbox": ("F4FAFA", "E2EFF0"),
        "dbutton": ("FFFFFF", "BCD9E0"), "dtext": ("FFFFFF", "F0F7F9"),
        "popbkg": ("F8FDFD", "E5F0F2"), "info": ("F5FBFC", "D6E8EB"),
        "slide": ("D5E6E9", "CADDE1"), "slider": ("B5D9E1", "83B0C0"),
    },
    "graphite": {
        "wtitle": ("D8DCEC", "A8B1CA"), "wtitleu": ("ECEEF4", "C6CAD9"),
        "exterior": ("F0F1F6", "CDD2DF"), "dbox": ("F8F9FC", "E8EAF2"),
        "dbutton": ("FFFFFF", "CCD2E3"), "dtext": ("FFFFFF", "F2F3F8"),
        "popbkg": ("FAFAFD", "ECEEF6"), "info": ("F7F8FC", "DDDFF0"),
        "slide": ("E1E3ED", "D5D9E7"), "slider": ("CCD1E8", "A1ABC9"),
    },
}


def rgb_1000(hex_color: str) -> tuple[int, int, int]:
    return tuple((channel * 1000 + 127) // 255 for channel in bytes.fromhex(hex_color))


def ximg(top: str, bottom: str, height: int = 20) -> bytes:
    """Bande XIMG planaire, invariance horizontale et dégradé vertical."""
    planes, width = 8, 16
    header = pack(">8H4sH", 1, 11 + 3 * (1 << planes), planes, 1, 85, 85,
                  width, height, b"XIMG", 0)
    start, end = rgb_1000(top), rgb_1000(bottom)
    colors = bytearray()
    for row in range(height):
        colors += pack(">3H", *(a + (b - a) * row // (height - 1) for a, b in zip(start, end)))
    colors += bytes((256 - height) * 6)
    # Chaque ligne a huit plans RLE uniformes de deux octets.
    content = bytes(0x82 if row & (1 << plane) else 0x02
                    for row in range(height) for plane in range(planes))
    return header + colors + content


def icon_art(name: str) -> list[list[int]]:
    """Silhouettes originales 32 × 32, découpées sur le fond par un masque."""
    pixels = [[0] * 32 for _ in range(32)]
    ink, shadow, main, light, pale, white, accent = range(FIRST_PEN, FIRST_PEN + 7)

    def shape(x0, y0, x1, y1, color, radius=0):
        for y in range(y0, y1):
            for x in range(x0, x1):
                u = max(x0 + radius - x, 0, x - (x1 - radius - 1))
                v = max(y0 + radius - y, 0, y - (y1 - radius - 1))
                if u * u + v * v <= radius * radius:
                    pixels[y][x] = color

    if name in ("FOLDER", "MINT FOLDER"):
        shape(3, 10, 29, 28, ink, 3)
        shape(4, 7, 16, 15, shadow, 2)
        shape(5, 9, 15, 15, light, 1)
        shape(4, 12, 28, 26, main, 2)
        shape(5, 13, 27, 16, light, 1)
        if name == "MINT FOLDER":
            shape(7, 17, 15, 25, pale, 1)
            shape(17, 18, 24, 21, pale, 1)
            shape(16, 20, 20, 24, pale, 1)
    elif name in ("HARD DISC", "REMOVABLE", "FLOPPY"):
        shape(4, 6, 28, 28, ink, 4)
        shape(5, 7, 27, 24, shadow, 3)
        shape(6, 8, 26, 19, pale, 2)
        shape(7, 9, 25, 16, white, 2)
        shape(8, 21, 21, 23, main, 1)
        shape(22, 21, 25, 24, accent, 1)
        if name == "REMOVABLE":
            shape(14, 9, 18, 17, main, 1)
            shape(11, 12, 21, 14, main, 1)
        elif name == "FLOPPY":
            shape(11, 10, 21, 14, main, 1)
    elif name == "TRASH":
        shape(8, 10, 24, 28, ink, 3)
        shape(9, 12, 23, 26, pale, 2)
        shape(6, 9, 26, 13, shadow, 2)
        shape(12, 6, 20, 10, main, 2)
        for x in (11, 15, 19):
            shape(x, 15, x + 1, 24, shadow)
    elif name == "GEM APP":
        shape(3, 6, 29, 27, ink, 3)
        shape(4, 7, 28, 25, pale, 2)
        shape(5, 8, 27, 13, main, 1)
        shape(7, 10, 9, 12, white)
        shape(11, 10, 13, 12, accent)
        shape(7, 16, 14, 22, light, 1)
        shape(16, 16, 25, 18, shadow, 1)
        shape(16, 20, 23, 22, main, 1)
    elif name in ("FILE", "TEXT FILE"):
        shape(7, 4, 25, 29, ink, 3)
        shape(8, 5, 24, 27, white, 2)
        shape(17, 5, 24, 12, pale, 2)
        for y in (14, 18, 22):
            shape(11, y, 21, y + 1, main)
    return pixels


def bitmap(pixels: list[list[int]], planes: int) -> bytes:
    return b"".join(pack(">I", sum(1 << (31 - x) for x, color in enumerate(row)
                                     if color & (1 << plane)))
                    for plane in range(planes) for row in pixels)


def style_icons(path: Path, palette: bytes) -> None:
    # Extension CICON de la ressource GEM. On conserve les en-têtes, noms et
    # variantes 4 plans, puis ajoute ou remplace la variante 8 plans.
    original = path.read_bytes()
    base_size, = unpack_from(">H", original, 34)
    length, pointers, palette_at = unpack_from(">III", original, base_size)
    if length != len(original) or not 0 < pointers < palette_at == length - 2048:
        raise ValueError(f"{path}: unsupported TeraDesk icon resource")
    cursor = pointers
    while original[cursor:cursor + 4] != b"\xff" * 4 and cursor < palette_at:
        cursor += 4
    count = (cursor - pointers) // 4
    cursor += 4
    output = bytearray(original[:cursor])

    for _ in range(count):
        start = cursor
        name_at, = unpack_from(">I", original, start + 8)
        width, height = unpack_from(">HH", original, start + 22)
        variants, = unpack_from(">I", original, start + 34)
        size = ((width + 15) // 16) * 2 * height
        cursor += 38 + 2 * size + 12
        block = bytearray(original[start:cursor])
        name = original[name_at:original.index(0, name_at)].decode("ascii")
        # Le libellé et les deux bitmaps mono se trouvent dans le bloc,
        # mais leurs adresses enregistrées sont relatives au fichier entier.
        for field in (0, 4, 8):
            address, = unpack_from(">I", block, field)
            if start <= address < cursor:
                pack_into(">I", block, field, len(output) + address - start)
        pixels = icon_art(name) if (width, height) == (32, 32) else []
        customize = any(map(any, pixels))
        kept = 0
        for _ in range(variants):
            planes, _, _, selected, _, _ = unpack_from(">H5I", original, cursor)
            end = cursor + 22 + (planes + 1) * size * (2 if selected else 1)
            if planes != 8 or not customize:
                block += original[cursor:end]
                kept += 1
            cursor = end
        if customize:
            if name in ("HARD DISC", "FLOPPY", "REMOVABLE", "MINT FOLDER"):
                char_x, char_y = (8, 17) if name == "MINT FOLDER" else (7, 10)
                pack_into(">HH", block, 14, char_x, char_y)
            mask = bitmap([[bool(color) for color in row] for row in pixels], 1)
            selected = [[color + 8 if color else 0 for color in row] for row in pixels]
            block += pack(">H5I", 8, 0, 0, 1, 0, 0) + bitmap(pixels, 8) + mask + bitmap(selected, 8) + mask
            kept += 1
        pack_into(">I", block, 34, kept)
        output += block

    if cursor != palette_at:
        raise ValueError(f"{path}: invalid TeraDesk icon resource")
    pack_into(">I", output, base_size + 8, len(output))
    # XaAES exige que les 16 premières entrées aient chacune un index VDI
    # unique. La palette d'origine était ignorée avec ses seules icônes 4 plans.
    for pen in range(256):
        start = 4 + pen * 6
        output += palette[start:start + 6] + pack(">H", pen)
    pack_into(">I", output, base_size, len(output))
    path.write_bytes(output)


def style_xaaes(xaaes: Path, theme: str) -> bytes:
    for depth in ("8b", "hc"):
        textures = xaaes / theme / depth
        textures.mkdir(parents=True, exist_ok=True)
        for name, (top, bottom) in TEXTURES[theme].items():
            (textures / f"{name}.img").write_bytes(ximg(top, bottom))
    config = xaaes / "xaaes.cnf"
    previous = config.read_text(encoding="latin-1").splitlines()
    pal = xaaes / "pal"
    palette = bytearray((pal / "gem.pal").read_bytes())
    for offset, color in enumerate(ICON_COLORS[theme]):
        normal = rgb_1000(color)
        pack_into(">3H", palette, 4 + 6 * (FIRST_PEN + offset), *normal)
        pack_into(">3H", palette, 4 + 6 * (FIRST_PEN + 8 + offset),
                  *(component * 3 // 4 for component in normal))
    (pal / f"{theme}.pal").write_bytes(palette)
    gradient = xaaes / "gradient"
    original = bytearray((gradient / "default.grd").read_bytes())
    # XaAES gradients.h : 41 enregistrements (128 octets m68k) entre 1111 et
    # 1112. On conserve les méthodes, dimensions et positions des arrêts.
    if len(original) != 4 + 41 * 128 or original[:2] != b"\x11\x11" or original[-2:] != b"\x11\x12":
        raise ValueError(f"{gradient}: unsupported XaAES gradient resource")
    textures = TEXTURES[theme]
    active_title = ("356B81", "204C61") if theme == "ocean" else ("505E75", "343B50")
    window = (
        textures["slide"], textures["slide"], textures["slider"], textures["slider"],
        textures["slide"], textures["slide"], textures["slider"], textures["slider"],
        active_title, textures["wtitleu"], textures["info"], textures["info"],
        textures["exterior"], textures["exterior"],
    )
    stops = window + (active_title, textures["wtitleu"], textures["exterior"]) + window + (
        textures["info"], textures["wtitleu"], textures["slider"], textures["dbutton"],
        textures["slider"], textures["dbutton"], textures["popbkg"], textures["dbox"],
        textures["dbox"], textures["dtext"],
    )
    for index, (top, bottom) in enumerate(stops):
        begin = 2 + index * 128
        if unpack_from(">I", original, begin)[0] != 0xFF + index:
            raise ValueError(f"{gradient}: unexpected XaAES gradient index {index}")
        pack_into(">9H", original, begin + 32, *rgb_1000(top), *rgb_1000(bottom), *rgb_1000(bottom))
    (gradient / f"{theme}.grd").write_bytes(original)
    settings = {
        "textures": theme, "textures_cache": "no", "remap_cicons": "yes",
        "palette": theme, "gradients": theme,
        "widgets": "widgets/styl_wdg.rsc" if theme == "ocean" else "widgets/ligt_wdg.rsc",
    }
    retained = [line for line in previous if line.partition("=")[0].strip().lower() not in settings]
    retained.extend(("", "# NeoST Workstation", *(f"{key} = {value}" for key, value in settings.items()), ""))
    config.write_bytes("\r\n".join(retained).encode("latin-1"))
    return bytes(palette)

def apply(tree: Path, system: Path, width: int, height: int, theme: str) -> None:
    if theme not in ("ocean", "graphite"):
        raise ValueError(f"unknown workstation theme: {theme}")
    desk = system / "sys-root" / "opt" / "GEM" / "teradesk"
    desktop_settings(desk / "TERADESK.INF", width, height)
    palette = style_xaaes(system / "xaaes", theme)
    style_icons(desk / "CICONS.RSC", palette)
