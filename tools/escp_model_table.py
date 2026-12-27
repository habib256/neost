#!/usr/bin/env python3
"""Dépouille le tableau des commandes 9 aiguilles du manuel ESC/P d'Epson, par modèle.

[B] Epson, « ESC/P Reference Manual », éd. de décembre 1997, « Command Table »,
    « 9-Pin Printers », p. T-22 à T-37 (pages 361 à 376 du PDF). Une colonne par
    imprimante, une ligne par commande ou par valeur de paramètre, une coche par case.

Le tableau court sur des pages en vis-à-vis : seules les pages paires portent le nom
des lignes, les pages impaires se lisent à la même hauteur. L'outil relit donc les
coordonnées des mots (`pdftotext -bbox`, paquet poppler) et non le texte à plat.

Sortie : les lignes de `kModels` de src/io/EscpModels.hpp, à recopier telles quelles.

    python3 tools/escp_model_table.py extern/datasheets/Epson_ESCP_Reference_1997.pdf
"""
import html
import re
import subprocess
import sys

# Clé de NeoST, nom de la colonne du tableau (espaces ôtés).
MODELS = [("rx80", "RX-80"), ("fx80", "FX-80"), ("jx80", "JX-80"), ("ex800", "EX-800"),
          ("lx800", "LX-800"), ("ap2000", "ActionPrinter2000"), ("lx810", "LX-810")]
FIRST_PAGE, LAST_PAGE = 361, 376
NAME_LIMIT = 240.0          # abscisse où finissent les noms de ligne et commencent les colonnes
COMMAND = re.compile(r"^(?:\* )?(ESC (?:SP|SO|SI|EM|\( .|\S)|BEL|BS|HT|LF|VT|FF|CR|SO|SI|DC[1-4]|CAN|DEL)(?= |$)")


def rows(words, half=False):
    lines = {}
    for x0, y, x1, w in words:
        lines.setdefault(round(y), []).append((x0, x1, w))
    merged = []
    for y in sorted(lines):
        if merged and y - merged[-1][0] <= 1:
            merged[-1][1].extend(lines[y])
        else:
            merged.append([y, lines[y]])
    return [(y, sorted(v)) for y, v in merged]


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    text = subprocess.run(["pdftotext", "-f", str(FIRST_PAGE), "-l", str(LAST_PAGE), "-bbox",
                           sys.argv[1], "-"], check=True, capture_output=True).stdout.decode("utf-8", "replace")
    pages = []
    for page in text.split("<page ")[1:]:
        pages.append([(float(a), float(b), float(c), html.unescape(w)) for a, b, c, w in re.findall(
            r'<word xMin="([\d.]+)" yMin="([\d.]+)" xMax="([\d.]+)" yMax="[\d.]+">(.*?)</word>', page)])
    have = {}                                   # colonne → ensemble de clés de ligne
    # Les pages vont par quatre : T-22 (noms) + T-23, T-24 (noms) + T-25, puis la suite.
    for base in range(0, len(pages), 2):
        named = rows(pages[base])
        names, current = {}, None
        for y, line in named:
            # La coche du tableau est un « 3 » en police de symboles : on ne l'écarte donc
            # pas du nom de la ligne, où « ESC 3 » est une commande.
            label = " ".join(w for x0, _, w in line if x0 < NAME_LIMIT)
            # Coquille du manuel (T-34) : la ligne « ESC I Select immediate print mode »
            # est ESC i, que décrit la page C-215.
            label = label.replace("ESC I Select immediate", "ESC i Select immediate")
            if y < 100 or not label:
                continue
            m = COMMAND.match(label)
            if m:
                current = m.group(1)
                names[y] = current
            elif current and re.match(r"^\d+\b", label):
                names[y] = f"{current}:{label.split()[0]}"
        for page in pages[base:base + 2]:
            own = page is pages[base]
            lines = rows(page)
            columns = []
            for y, line in lines:
                if not 60 < y < 100:
                    continue
                for x0, x1, w in line:
                    if (own and x0 < NAME_LIMIT) or w in ("S", "N", "3") or re.fullmatch(r"19\d\d", w):
                        continue
                    centre = (x0 + x1) / 2
                    for column in columns:
                        if abs(column[0] - centre) < 9:
                            column[1] += w
                            break
                    else:
                        columns.append([centre, w])
            for y, line in lines:
                if y < 100 or not names:
                    continue
                nearest = min(names, key=lambda k: abs(k - y))
                if abs(nearest - y) > 3:
                    continue
                for x0, x1, w in line:
                    if w != "3" or (own and x0 < NAME_LIMIT):
                        continue
                    centre = (x0 + x1) / 2
                    column = min(columns, key=lambda k: abs(k[0] - centre))
                    if abs(column[0] - centre) < 9:
                        have.setdefault(column[1], set()).add(names[nearest])
    codes = {"SP": 0x20, "SO": 0x0E, "SI": 0x0F, "EM": 0x19}
    for key, column in MODELS:
        got = have.get(column)
        if not got:
            sys.exit(f"colonne introuvable : {column}")
        esc, ctrl, dens, sets = set(), [], 0, 0
        for name in got:
            if re.search(r":\d+$", name):
                cmd, value = name.rsplit(":", 1)
                if cmd == "ESC *" and int(value) < 8:
                    dens |= 1 << int(value)
                if cmd == "ESC R" and int(value) < 16:
                    sets |= 1 << int(value)
            elif name.startswith("ESC "):
                token = name[4:]
                esc.add(codes[token] if token in codes else ord(token[0]) if not token.startswith("( ") else ord("("))
            else:
                ctrl.append(name)
        # [B]/[F] Deux cases où le tableau se contredit pour les LX-800, LX-810 et
        #     ActionPrinter 2000. Il leur donne ESC G sans ESC H, soit une double frappe
        #     qu'on ne pourrait plus annuler, et la densité 3 de ESC * (240 dpi) sans
        #     ESC Z, qui est la même image. On suit la ligne la plus large.
        #     [B] LX-800 : LX-800 User's Manual, 1987, p. A-24 (ESC H) et A-31 (ESC Z), p. PDF 100
        #     et 107. [F] LX-810 et ActionPrinter 2000, supposées pareilles : leur manuel n'a pas été lu.
        if ord("G") in esc:
            esc.add(ord("H"))
        # [B] Epson, « FX-80/FX-100 User's Manual, Volume 1 », © 1984, p. PDF 90 (73),
        #     259 (242), 222 (205) et 217 (200) : quatre commandes que le tableau de 1997 omet.
        if key == "fx80":
            esc.update(map(ord, "!#%&"))
        if dens & 8:
            esc.add(ord("Z"))
        lo = sum(1 << c for c in esc if c < 64)
        hi = sum(1 << (c - 64) for c in esc if c >= 64)
        print(f'    {{"{key}", 0x{lo:016X}ull, 0x{hi:016X}ull, 0x{dens:02X}, 0x{sets:04X}}},'
              f"   // {column} : {len(esc)} commandes ESC ; {' '.join(sorted(ctrl))}")


if __name__ == "__main__":
    main()
