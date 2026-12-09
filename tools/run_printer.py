#!/usr/bin/env python3
# =============================================================================
#  run_printer.py — l'imprimante FX-80 de bout en bout, sous EmuTOS.
#
#  Un programme GEMDOS envoie une page au port parallèle par le BIOS (Bconout sur PRN,
#  trap #13 fonction 3), exactement comme un traitement de texte : texte, styles, une
#  image en bandes de 8 aiguilles (ESC K), saut de page. Le headless tourne avec les
#  deux sorties de l'imprimante :
#    --printer FILE        les octets bruts, comparés à ce que le programme a envoyé ;
#    --printer-pages DIR   la feuille rendue par io/EscpPrinter, relue en PNG.
#  La feuille est vérifiée aux endroits attendus : encre sur la ligne de texte, papier
#  blanc entre les lignes, et le motif de l'image à sa place, à la case près.
#
#  Aucune ROM Atari : EmuTOS 192 Ko, lecteur C: GEMDOS, démarrage par --auto.
#
#    python3 tools/run_printer.py [--keep DOSSIER]
#
#  Code de sortie 0 si tout concorde, 1 sinon, 2 si un binaire de build/ manque.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
import argparse
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
ROM = ROOT / "roms" / "etos192us.img"

# Trame de la feuille (io/EscpPrinter.hpp).
DPI_X, DPI_Y = 240, 216
PAGE_W, PAGE_H = DPI_X * 17 // 2, DPI_Y * 11
LEFT_EDGE = DPI_X // 4


def program(payload: bytes) -> bytes:
    """Programme GEMDOS : Bconout(PRN, octet) pour chaque octet de `payload`, puis Pterm0."""
    data = payload + bytes(len(payload) & 1)
    words = [
        0x47FA, 0x001E,             # lea    data(pc),a3
        0x363C, len(payload) - 1,   # move.w #n-1,d3
        0x7000,                     # loop: moveq #0,d0
        0x101B,                     #       move.b (a3)+,d0
        0x3F00,                     #       move.w d0,-(sp)       caractère
        0x4267,                     #       clr.w  -(sp)          périphérique 0 : PRN
        0x3F3C, 0x0003,             #       move.w #3,-(sp)       Bconout
        0x4E4D,                     #       trap   #13
        0x5C8F,                     #       addq.l #6,sp
        0x51CB, 0xFFEE,             #       dbra   d3,loop
        0x4267,                     # clr.w  -(sp)                Pterm0
        0x4E41,                     # trap   #1
    ]
    text = b"".join(w.to_bytes(2, "big") for w in words) + data
    head = (0x601A).to_bytes(2, "big") + len(text).to_bytes(4, "big") + bytes(4 * 5) + bytes(2)
    return head + text + bytes(4)   # relocation : long nul = aucune


def read_png(path: Path):
    """(largeur, hauteur, rangées RVB) d'un PNG 8 bits RVB non entrelacé (util/Png)."""
    raw = path.read_bytes()
    assert raw[:8] == b"\x89PNG\r\n\x1a\n", "signature PNG"
    pos, idat, width, height = 8, b"", 0, 0
    while pos < len(raw):
        length, kind = struct.unpack(">I4s", raw[pos:pos + 8])
        body = raw[pos + 8:pos + 8 + length]
        if kind == b"IHDR":
            width, height, depth, colour = struct.unpack(">IIBB", body[:10])
            assert (depth, colour) == (8, 2), "PNG RVB 8 bits attendu"
        elif kind == b"IDAT":
            idat += body
        pos += 12 + length
    data = zlib.decompress(idat)
    stride = width * 3
    rows, prev = [], bytearray(stride)
    for y in range(height):
        f = data[y * (stride + 1)]
        line = bytearray(data[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a = line[i - 3] if i >= 3 else 0
            b = prev[i]
            c = prev[i - 3] if i >= 3 else 0
            if f == 1:
                line[i] = (line[i] + a) & 255
            elif f == 2:
                line[i] = (line[i] + b) & 255
            elif f == 3:
                line[i] = (line[i] + ((a + b) >> 1)) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(bytes(line))
        prev = line
    return width, height, rows


def main() -> int:
    ap = argparse.ArgumentParser(description="FX-80 printer, end to end under EmuTOS")
    ap.add_argument("--keep", help="copy the printed page and the raw capture into this folder")
    ap.add_argument("--frames", type=int, default=1200)
    args = ap.parse_args()
    for needed in (HEADLESS, ROM):
        if not needed.is_file():
            print(f"Build required or ROM missing: {needed}", file=sys.stderr)
            return 2

    # La page : deux lignes de texte, une ligne en gras, puis une image de 3 bandes de
    # 8 aiguilles à 60 dpi (ESC K) : un escalier, une aiguille par colonne.
    band = bytes(0x80 >> (x % 8) for x in range(64))
    payload = (b"\x1b@NeoST prints on an Epson FX-80\r\n"
               b"\r\n"
               b"\x1bEBOLD LINE\x1bF\r\n"
               b"\x1bA\x08" + b"".join(b"\x1bK" + bytes([len(band), 0]) + band + b"\r\n" for _ in range(3))
               + b"\x0c")

    fails = 0

    def check(label, ok, detail=""):
        nonlocal fails
        print(("PASS: " if ok else "FAIL: ") + label + (f" ({detail})" if detail and not ok else ""))
        fails += 0 if ok else 1

    with tempfile.TemporaryDirectory(prefix="neost-printer-") as work:
        d = Path(work)
        (d / "c").mkdir()
        (d / "c" / "PRINT.TOS").write_bytes(program(payload))
        raw, pages = d / "raw.bin", d / "pages"
        run = subprocess.run([str(HEADLESS), str(ROM), "--machine", "st", "--mem", "1m", "--no-disk",
                              "--gemdos", str(d / "c"), "--auto", "PRINT.TOS", "--frames", str(args.frames),
                              "--printer", str(raw), "--printer-pages", str(pages)],
                             cwd=ROOT, capture_output=True, text=True, timeout=300)
        check("headless exits cleanly", run.returncode == 0, run.stderr[-400:])
        got = raw.read_bytes() if raw.is_file() else b""
        check(f"raw capture equals the {len(payload)} bytes the program sent", got == payload,
              f"{len(got)} bytes captured")
        sheets = sorted(pages.glob("page-*.png")) if pages.is_dir() else []
        check("exactly one sheet ejected by the form feed", [p.name for p in sheets] == ["page-0001.png"],
              ", ".join(p.name for p in sheets) or "none")
        if sheets:
            width, height, rows = read_png(sheets[0])
            check("sheet is 8.5 x 11 inches at 240 x 216 dpi", (width, height) == (PAGE_W, PAGE_H), f"{width}x{height}")

            def ink(x0, y0, w, h):
                """Encre totale d'un rectangle de la zone imprimable (255 = noir)."""
                return sum(255 - rows[y][(LEFT_EDGE + x) * 3] for y in range(y0, y0 + h) for x in range(x0, x0 + w))

            line = DPI_Y // 6                       # interligne de 1/6 de pouce
            check("first text line carries ink", ink(0, 0, 31 * 24, 21) > 20000)
            check("no ink right of the 31 characters", ink(31 * 24 + 4, 0, 800, 21) == 0)
            check("second line is blank", ink(0, line, 1900, line - 2) == 0)   # un point déborde d une case
            plain = ink(0, 0, 4 * 24, 21)           # « NeoS »
            bold = ink(0, 2 * line, 4 * 24, 21)     # « BOLD »
            check("bold line is darker than plain text", bold > plain * 5 // 4, f"{bold} vs {plain}")
            # Image : colonne x de la bande b → aiguille x % 8, soit la case
            # (4 × x, haut + 24 × b + 3 × (x % 8)) ; les bandes se suivent à 8/72 de pouce.
            top = 3 * line
            hits = sum(rows[top + 24 * b + 3 * (x % 8)][(LEFT_EDGE + 4 * x) * 3] == 0
                       for b in range(3) for x in range(64))
            check("every graphics dot is where ESC K puts it", hits == 3 * 64, f"{hits}/192")
            check("nothing printed between two staircases",
                  ink(4 * 8 * 2 + 12, top, 6, 6) == 0 and ink(4 * 64 + 8, top, 600, 72) == 0)
            check("nothing below the graphics", ink(0, top + 72 + 8, 1900, 400) == 0)
        # Second passage, sur une JX-80 : la même chaîne avec le ruban de couleur. Un point
        # magenta (ESC r 1) puis un noir (ESC r 0), et ESC ! que la JX-80 n'a pas : ESC et
        # « ! » sont perdus, le paramètre « A » s'imprime.
        colour = b"\x1b@\x1br\x01\x1bK\x01\x00\x80\x1br\x00\x1bK\x01\x00\x80\r\n\x1b!A\x0c"
        (d / "c" / "PRINT.TOS").write_bytes(program(colour))
        pages2 = d / "pages-jx80"
        run = subprocess.run([str(HEADLESS), str(ROM), "--machine", "st", "--mem", "1m", "--no-disk",
                              "--gemdos", str(d / "c"), "--auto", "PRINT.TOS", "--frames", str(args.frames),
                              "--printer-model", "jx80", "--printer-pages", str(pages2)],
                             cwd=ROOT, capture_output=True, text=True, timeout=300)
        check("JX-80: headless exits cleanly", run.returncode == 0, run.stderr[-400:])
        check("JX-80: the log names the model", "Epson JX-80 printer" in run.stderr, run.stderr[-300:])
        sheets2 = sorted(pages2.glob("page-*.png")) if pages2.is_dir() else []
        check("JX-80: one sheet", len(sheets2) == 1, str(len(sheets2)))
        if sheets2:
            _, _, rows = read_png(sheets2[0])
            px = lambda x, y: tuple(rows[y][(LEFT_EDGE + x) * 3:(LEFT_EDGE + x) * 3 + 3])
            check("JX-80: ESC r 1 prints a magenta dot", px(0, 0) == (255, 0, 255), str(px(0, 0)))
            check("JX-80: ESC r 0 prints a black dot", px(4, 0) == (0, 0, 0), str(px(4, 0)))
            line = DPI_Y // 6
            lone = sum(255 - rows[y][(LEFT_EDGE + x) * 3 + 1] for y in range(line, line + 21) for x in range(24))
            after = sum(255 - rows[y][(LEFT_EDGE + x) * 3 + 1] for y in range(line, line + 21) for x in range(26, 400))
            check("JX-80: ESC ! is not a JX-80 command, its parameter prints", lone > 2000 and after == 0,
                  f"{lone}, {after}")
            sheets += sheets2 if args.keep else []
        bad = subprocess.run([str(HEADLESS), str(ROM), "--frames", "1", "--printer-model", "lq500"],
                             cwd=ROOT, capture_output=True, text=True, timeout=120)
        check("unknown --printer-model is refused", bad.returncode == 2 and "unknown model" in bad.stderr,
              f"rc={bad.returncode}")
        if args.keep:
            keep = Path(args.keep)
            keep.mkdir(parents=True, exist_ok=True)
            for f in [raw, *sheets]:
                if f.is_file():
                    shutil.copy(f, keep / (f.parent.name + "-" + f.name if f.parent.name != d.name else f.name))
            print(f"kept in {keep}")
    print("PRINTER OK" if not fails else f"PRINTER: {fails} FAIL")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
