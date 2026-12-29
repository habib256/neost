#!/usr/bin/env python3
"""Tests BLiTTER de Cyprian sur STE : sept programmes, une capture chacun, contre une référence au pixel.

Auteur des tests : Cyprian (exxosforum.co.uk, fil t=79 « Blitter recreation project », 2019-2022).
Ils montrent, couleur par couleur, quand le blitter prend le bus, combien d'accès il fait par
tranche (65/64), comment il démarre après une écriture du CPU (MOVE, ASL.W ou ADD.W sur $FF8A3C,
après un MULU ou un DIVS) et où tombent ses écritures dans les registres couleur du Shifter.

Les archives, photos du STE réel comprises, sont versionnées dans disks/etalons/cyprian/ depuis le
2026-12-10 : Cyprian a confirmé leur licence libre, redistribution sans modification et avec
attribution (disks/etalons/cyprian/README.txt). Octets d'origine, empreinte SHA-256 vérifiée à
chaque lecture. Une archive absente ou altérée dans ce dossier est un ÉCHEC (dépôt amputé). Un
autre dossier (--cache, $NEOST_CYPRIAN_CACHE) peut être rempli par --fetch (pièces jointes du
forum) ; une archive qui y manque rend le test NON EXÉCUTÉ (sortie 77).

Échelons (docs/REFERENCE_LADDER.md) et preuve de chaque référence : TESTS ci-dessous, et
docs/CASE_STUDIES.md « Tests BLiTTER de Cyprian ». Les images de tests/reference/cyprian/ sont des
captures NeoST ; leur grade vient de l'accord mesuré avec la photo du STE réel de Cyprian
(`hardware`) ou avec Hatari (`hatari`) quand aucune image de machine réelle n'existe.

  python3 tools/run_cyprian_blitter.py                  # EmuTOS 256 FR et TOS 1.62 UK
  python3 tools/run_cyprian_blitter.py --rom etos       # EmuTOS seul (palier fast)
  python3 tools/run_cyprian_blitter.py --photos         # remesure les photos (Pillow requis)
  python3 tools/run_cyprian_blitter.py --record         # repose les références (voir ⚠ plus bas)

⚠ --record ne se lance qu'après avoir établi l'accord avec la preuve de rang supérieur (photo,
puis Hatari), jamais pour rendre vert un rouge (docs/REFERENCE_LADDER.md, règle 1).

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
from __future__ import annotations

import argparse
import hashlib
import io
import os
import struct
import subprocess
import sys
import tempfile
import urllib.request
import zipfile
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from suite_result import report_cases

from check_ppm_nonuniform import parse_p6
from compare_screenshot import compare

ROOT = Path(__file__).resolve().parent.parent
HEADLESS = ROOT / "build" / ("neost-headless.exe" if sys.platform == "win32" else "neost-headless")
REF_DIR = ROOT / "tests" / "reference" / "cyprian"
OUT_DIR = ROOT / "tests" / "out" / "cyprian"
DEFAULT_CACHE = ROOT / "disks" / "etalons" / "cyprian"   # versionné
EXIT_SKIPPED = 77

FORUM = "https://www.exxosforum.co.uk/forum/download/file.php?id="
# Archives du fil t=79 (pièces jointes de Cyprian), empreinte de l'archive puis de chaque membre lu.
ARCHIVES = {
    "BLIT_TST.zip": {          # message du 2019-08-04 ; programmes et photos de 2008-2019
        "url": FORUM + "7784",
        "sha256": "d3f631d0998b9e867ded73229d2fa8e52e147f77868494ee926f857b7312d6f6",
    },
    "BLiT_R1.zip": {           # message du 2020-10-18
        "url": FORUM + "14761",
        "sha256": "84ebc7697dad52e4dc56b53c6de762dfee2422c04f75e23b42bdba2e2ce315f6",
    },
    "BLiT_H6a4h.zip": {        # message du 2022-10-29
        "url": FORUM + "28054",
        "sha256": "803108fabbc892e86331721ccb12f61bfa03f523fb9d2c93117d8ced61559be3",
    },
    "BLiT_H6a4c.zip": {        # Atari-Forum p=313292, 2017-03-07 (pièce jointe réservée aux membres)
        "url": None,
        "sha256": "3f55f75ba8fae94a68e5bddff408a09e2d25d3520f50df56911dc0884f73025e",
    },
}

# Chaque test : programme lancé par le bureau (--gemdos/--auto), capture du buffer 416×276 après
# un nombre fixe de trames (ROMS), comparée au pixel (0 écart admis).
TESTS = [
    {"id": "h6a", "archive": "BLIT_TST.zip", "member": "BLIT_H6A.TOS", "dos": "H6A.TOS",
     "sha256": "8fa6b84346bb24a0c5727e7a9aa165dcc97004ad087eb54a4a75708c2d838673",
     "ref_kind": "hardware",
     "evidence": "[A] photo BLIT_H6A.JPG (sha256 1fde89bb…) : 1,62 période de bandes entre la "
                 "rangée du haut et les barres verticales (période 115 px photo) ; NeoST 1,58 "
                 "(65 lignes), avant le correctif 3,1 (33 lignes). Boîte rouge de 4 accès bus "
                 "(16 px), comme Cyprian la relève sur un STE réel (fil t=79, 2020-10-18, "
                 "« 1st image »). Hatari : 0 px."},
    {"id": "h6a4f", "archive": "BLIT_TST.zip", "member": "BLiT_H6a4f.TOS", "dos": "H6A4F.TOS",
     "sha256": "3a05307fa748fcd16ccf14291e9e9f61fbb3e1df826705c9aa2a547333c3d0c3",
     "ref_kind": "hardware",
     "evidence": "[A] photo BLiT_H6a4f.jpg (sha256 41fc12e5…) : centres des barres rouges à "
                 "−184,4 et +72,1 px ST du centre de la rangée de chiffres ; NeoST −185,8 et "
                 "+71,0 (avant le correctif −125,6 et +131,2). Hatari : 0 px."},
    {"id": "h6a4h", "archive": "BLiT_H6a4h.zip", "member": "BLiT_H6a4h.TOS", "dos": "H6A4H.TOS",
     "sha256": "7d2ba69e4bced14ae0cb3beff0a04ee7ef8b82e935c194360596ab3766455cb2",
     "ref_kind": "hatari",
     "evidence": "[D] l'image attendue jointe (BLiT_H6a4h.png, 832×552, la géométrie des "
                 "captures 2× d'Hatari) est une capture d'émulateur : égale à Hatari 36a8acf0 et "
                 "à NeoST au pixel. Aucune image de machine réelle publiée."},
    {"id": "h6a4c", "archive": "BLiT_H6a4c.zip", "member": "BLiT_H6a4c.TOS", "dos": "H6A4C.TOS",
     "sha256": "e53c3b1c2cf2819cca8542f57d117c8b8bb9681d1f1c16a86c3fd9352dfd4ded",
     "ref_kind": "hardware",
     "evidence": "[A] BLiT_H6a4c.png (sha256 5b224dbe…), 1040 STE de Cyprian (Atari-Forum p=313292, "
                 "« real hardware » confirmé p=313395) : blit retardé par 30 DIVS. Débuts et fins des "
                 "traits noirs à 0,3 px ST près (48,3 à 313,0 ; NeoST 48,2 à 313,0) ; bords gauches des "
                 "barres rouges à −28,0 et 229,0, NeoST −28,1 et 228,7. Leurs bords droits diffèrent "
                 "de 1,8 px, au seuil de couleur choisi dans la capture."},
    {"id": "ste", "archive": "BLIT_TST.zip", "member": "BLT_STE.TOS", "dos": "STE.TOS",
     "sha256": "367a940b83cdaf20e7178f5d9649e7c2ad8dc8831020102228c99e306b41f25c",
     "ref_kind": "hardware",
     "evidence": "[A] photo BLT_STE.jpg (sha256 8c7f4977…), relevée à la main : crans des lignes "
                 "bleues à 213,8 et 278,5 px ST (repères : les deux tirets sous les groupes), NeoST "
                 "213 et 277. "
                 "Hatari : 0 px."},
    {"id": "ste2", "archive": "BLIT_TST.zip", "member": "BLT_STE2.TOS", "dos": "STE2.TOS",
     "sha256": "17bd14e8a05e788b49fbf66756511d0038b8b31866ffd37192befc4bb6fa6fcf",
     "ref_kind": "hardware",
     "evidence": "[A] photo BLT_STE2_HW.JPG (sha256 271fa274…) : rangées 6-15 décalées de "
                 "7,9 px ST sur les rangées 1-5, NeoST 8 (avant le correctif 12) ; la 1re ligne "
                 "de la rangée 5 porte le motif du blitter à droite, pas un trait bleu. Hatari "
                 "36a8acf0 : 139 px d'écart, tous sur cette ligne (y=73, x≥265), où il trace un "
                 "trait bleu que la photo contredit."},
    {"id": "r1", "archive": "BLiT_R1.zip", "member": "BLiT_R1.TOS", "dos": "R1.TOS",
     "sha256": "76d1d44d5d33308eb7ec01720c345ca14f62a62cc112e95fa2493abf9286b368",
     "ref_kind": "hatari",
     "evidence": "[D] l'image jointe (BLiT_R1.png, 384×270, $F rendu 240 : capture "
                 "d'émulateur, Steem probablement) a les mêmes boîtes que NeoST au pixel ; elle "
                 "ne diffère que sur la rangée de texte (police du TOS). Hatari 36a8acf0 : 0 px."},
]

# ROM : EmuTOS 256 FR (libre, 50 Hz par son en-tête) fait foi ; TOS 1.62 UK (privé) doit rendre
# la même image. EmuTOS 256 US démarre à 60 Hz : BLIT_H6A, BLT_STE et BLT_STE2 ne posent pas la
# fréquence eux-mêmes, d'où l'image FR. Trames : image stable dès 400 sous EmuTOS 1 Mo ; TOS 1.62
# teste 4 Mo et attend le disque avant de lancer le programme, d'où 1 500.
ROMS = {
    "etos": ("roms/etos256fr.img", "1m", 500),
    "tos": ("roms/tos162uk.img", "4m", 1500),
}


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def fetch(cache: Path, name: str) -> str | None:
    """Télécharge une archive dans le cache, empreinte vérifiée. Rend un message d'erreur ou None."""
    spec = ARCHIVES[name]
    if spec["url"] is None:
        return f"{name}: no public download, see disks/etalons/cyprian/README.txt"
    req = urllib.request.Request(spec["url"], headers={"User-Agent": "NeoST-bench"})
    try:
        with urllib.request.urlopen(req, timeout=60) as r:
            data = r.read(4 << 20)
    except OSError as exc:
        return f"{name}: download failed ({exc})"
    if sha256(data) != spec["sha256"]:
        return f"{name}: SHA-256 mismatch ({sha256(data)[:16]}…), file rejected"
    cache.mkdir(parents=True, exist_ok=True)
    tmp = cache / (name + ".part")
    tmp.write_bytes(data)
    tmp.replace(cache / name)
    print(f"  fetched {name} ({len(data)} bytes, SHA-256 OK)")
    return None


def load_member(cache: Path, test: dict) -> tuple[bytes | None, str | None]:
    """Programme du test lu dans l'archive du cache. (données, None) ou (None, raison)."""
    arc = cache / test["archive"]
    if not arc.exists():
        return None, f"{test['archive']} absent from {cache}"
    data = arc.read_bytes()
    if sha256(data) != ARCHIVES[test["archive"]]["sha256"]:
        return None, f"{test['archive']}: SHA-256 mismatch"
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        prog = z.read(test["member"])
    if sha256(prog) != test["sha256"]:
        return None, f"{test['member']}: SHA-256 mismatch"
    return prog, None


def capture(prog: bytes, test: dict, rom_key: str) -> tuple[Path | None, str]:
    rom, mem, frames = ROMS[rom_key]
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    out = OUT_DIR / f"{test['id']}_{rom_key}.ppm"
    out.unlink(missing_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        d = Path(tmp)
        (d / test["dos"]).write_bytes(prog)
        cmd = [str(HEADLESS), str(ROOT / rom), "--machine", "ste", "--mem", mem, "--no-disk",
               "--gemdos", str(d), "--gemdos-ro", "--auto", "C:\\" + test["dos"],
               "--frames", str(frames), "--screenshot", str(out)]
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=600)
    if r.returncode or not out.exists():
        return None, f"headless failed (rc={r.returncode}): {(r.stdout + r.stderr)[-800:]}"
    return out, ""


def write_png(ppm: Path, png: Path) -> None:
    w, h, px = parse_p6(ppm.read_bytes())
    rows = b"".join(b"\0" + px[y * w * 3:(y + 1) * w * 3] for y in range(h))
    chunk = lambda tag, data: (struct.pack(">I", len(data)) + tag + data
                               + struct.pack(">I", zlib.crc32(tag + data)))
    png.parent.mkdir(parents=True, exist_ok=True)
    png.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                    + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


# -----------------------------------------------------------------------------
#  Mesures sur les photos (--photos) : ce qui donne leur grade A aux références.
# -----------------------------------------------------------------------------
def photo_report(cache: Path) -> int:
    try:
        from PIL import Image
    except ImportError:
        print("photos: Pillow absent — mesure sautée")
        return EXIT_SKIPPED
    arc = cache / "BLIT_TST.zip"
    if not arc.exists():
        print(f"photos: {arc} absent (--fetch)")
        return EXIT_SKIPPED
    z = zipfile.ZipFile(arc)
    photo = lambda n: Image.open(io.BytesIO(z.read(n))).convert("RGB")

    def bars(im, dy0, dy1, by, xa, xb):
        # Centres des barres rouges en px ST, relatifs au centroïde de la rangée de chiffres
        # « 1234567890 » ×4 (insensible au flou symétrique) ; échelle = étendue des chiffres / 319.
        px = im.load()
        dark = [(x, 255 - sum(px[x, y]) / 3) for x in range(xa, xb) for y in range(dy0, dy1)
                if sum(px[x, y]) / 3 < 90]
        xs = [x for x, _ in dark]
        cen = sum(x * v for x, v in dark) / sum(v for _, v in dark)
        sc = (max(xs) - min(xs) + 1) / 319.0
        red = lambda q: q[0] > 120 and q[0] > 2 * q[1] and q[0] > 2 * q[2]
        out, x = [], 0
        while x < im.size[0]:
            if red(px[x, by]):
                s = x
                while x < im.size[0] and red(px[x, by]):
                    x += 1
                if x - s >= 2:
                    out.append(((s + x - 1) / 2 - cen) / sc)
            x += 1
        return out

    def capture_in_reference_frame(path):
        image = Image.open(path).convert("RGB")
        return image.crop((0, 9, 416, 285)) if image.size == (416, 285) else image

    print("BLiT_H6a4f — red bar centres, ST px from the digit row centroid:")
    print("  real STE photo :", ", ".join(f"{v:+.1f}" for v in bars(photo("BLiT_H6a4f.jpg"), 22, 37, 200, 60, 760)))
    cap = OUT_DIR / "h6a4f_etos.ppm"
    if cap.exists():
        print("  NeoST          :", ", ".join(f"{v:+.1f}" for v in bars(capture_in_reference_frame(cap), 29, 36, 100, 0, 416)))

    # BLT_STE2 : décalage horizontal des rangées 6-15 sur la rangée 1, par corrélation des profils
    # RVB (3 lignes) de chaque bande, sous-pixel ; échelle : période des tirets (8 px ST).
    im = photo("BLT_STE2_HW.JPG"); px = im.load()
    prof = lambda yc: [[sum(px[x, y][c] for y in (yc - 1, yc, yc + 1)) for c in range(3)]
                       for x in range(im.size[0])]

    def corr(a, b, s, x0=60, x1=330):
        xs = range(x0, x1)
        ma = [sum(a[x][c] for x in xs) / len(xs) for c in range(3)]
        mb = [sum(b[x + s][c] for x in xs) / len(xs) for c in range(3)]
        num = sa = sb = 0.0
        for x in xs:
            for c in range(3):
                da, db = a[x][c] - ma[c], b[x + s][c] - mb[c]
                num += da * db; sa += da * da; sb += db * db
        return num / ((sa * sb) ** 0.5 + 1e-9)

    rows = [99, 118, 137, 156, 175, 195, 214, 234, 253, 273, 292, 312, 331, 351, 370]
    ref = prof(rows[0]); shifts = []
    for yc in rows[1:]:
        p = prof(yc); cs = {s: corr(ref, p, s) for s in range(-30, 31)}
        s = max(cs, key=cs.get); a, b, c = cs.get(s - 1, cs[s]), cs[s], cs.get(s + 1, cs[s])
        den = a - 2 * b + c
        shifts.append(s + (0.5 * (a - c) / den if den else 0.0))
    # Tirets de la ligne pointillée (y=82) : 16 périodes de 8 px ST entre x=208 et x=459.
    scale = (459 - 208) / (16 * 8)
    late = shifts[4:]
    print("BLT_STE2 — rows 6-15 vs rows 1-5, ST px (photo px / %.2f):" % scale)
    print(f"  real STE photo : {sum(late) / len(late) / scale:+.2f}  (rows 2-5: "
          f"{max(abs(v) for v in shifts[:4]) / scale:.2f} at most)")
    # 1re ligne de la rangée 5 (y photo 169-171) : écart bleu − rouge à droite (x 540-740) ; un
    # trait bleu y donnerait l'écart de la même ligne à gauche (x 380-500), où il est bleu.
    blue = lambda y, x0, x1: sum(px[x, y][2] - px[x, y][0] for x in range(x0, x1)) / (x1 - x0)
    print("  row 5, 1st line, blue-red : right %.0f, left (blue run) %.0f, row 4 right %.0f"
          % (sum(blue(y, 540, 740) for y in (169, 170, 171)) / 3,
             sum(blue(y, 380, 500) for y in (169, 170, 171)) / 3,
             sum(blue(y, 540, 740) for y in (149, 150, 151)) / 3))
    cap = OUT_DIR / "ste2_etos.ppm"
    if cap.exists():
        e = capture_in_reference_frame(cap); ep = e.load()
        r1 = [ep[x, 38] for x in range(416)]; r6 = [ep[x, 83] for x in range(416)]
        best = max(range(-24, 25), key=lambda s: sum(r6[x + s] == r1[x] for x in range(30, 180)))
        right = sum(ep[x, 73] == (0, 0, 255) for x in range(273, 373))
        print(f"  NeoST          : {best:+d} ; row 5 1st line, pure blue px in x 273-372: {right}/100")

    # BLIT_H6A : nombre de périodes de bandes (sombre + claire) entre le bas de la rangée du haut et
    # le haut de la zone des barres verticales. Sans hypothèse d'échelle : une période de 65 lignes
    # en loge 1,6, une de 33 lignes 3,1. Photo : transitions sombre/claire par colonne (seuil 110).
    im = photo("BLIT_H6A.JPG").convert("L"); px = im.load()

    def trans(pix, x, y0, y1, half=3):
        col = [sum(pix[xx, y] for xx in range(x - half, x + half + 1)) / (2 * half + 1)
               for y in range(y1)]
        return [y for y in range(y0, y1) if (col[y - 1] >= 110) != (col[y] >= 110)]

    per = [t[2] - t[0] for t in (trans(px, x, 85, 265) for x in (220, 280, 340)) if len(t) >= 3]
    period = sum(per) / len(per)
    span = trans(px, 100, 85, 265)[-1] - 75          # haut des barres − bas de la rangée du haut (y 75)
    print(f"BLIT_H6A — band periods between the top row and the stripes:")
    print(f"  real STE photo : {span / period:.2f}  (period {period:.0f} px, span {span} px)")
    cap = OUT_DIR / "h6a_etos.ppm"
    if cap.exists():
        e = capture_in_reference_frame(cap).convert("L"); ep = e.load()
        # Jusqu'à la rangée 273 : les deux suivantes sont sous VBLANK, donc noires.
        t = trans(ep, 120, 36, 274, half=8)
        stripes = trans(ep, 60, 36, 274, half=8)[-1]
        print(f"  NeoST          : {(stripes - 34) / (t[2] - t[0]):.2f}  (period {t[2] - t[0]} lines)")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--cache", type=Path,
                    default=Path(os.environ.get("NEOST_CYPRIAN_CACHE", DEFAULT_CACHE)),
                    help="directory of the archives (default: $NEOST_CYPRIAN_CACHE or the versioned "
                         "disks/etalons/cyprian)")
    ap.add_argument("--fetch", action="store_true", help="download the missing archives (SHA-256 checked)")
    ap.add_argument("--rom", choices=("all", "etos", "tos"), default="all")
    ap.add_argument("--only", help="comma-separated test ids")
    ap.add_argument("--record", action="store_true",
                    help="write the references from the EmuTOS captures (after a verdict only)")
    ap.add_argument("--photos", action="store_true", help="measure the real-STE photos (Pillow)")
    a = ap.parse_args()

    if not HEADLESS.exists():
        print(f"{HEADLESS} absent — cmake --build build", file=sys.stderr)
        return 2
    if not (ROOT / ROMS["etos"][0]).exists():
        print(f"{ROMS['etos'][0]} absent: free ROM missing, broken checkout", file=sys.stderr)
        return 2
    if a.record and a.rom != "etos":
        print("--record writes the EmuTOS captures: use it with --rom etos", file=sys.stderr)
        return 2
    tests = [t for t in TESTS if not a.only or t["id"] in a.only.split(",")]
    unknown = set(a.only.split(",")) - {t["id"] for t in TESTS} if a.only else set()
    if unknown:
        print(f"unknown test id(s): {', '.join(sorted(unknown))} "
              f"(known: {', '.join(t['id'] for t in TESTS)})", file=sys.stderr)
        return 2
    if a.fetch:
        for name in sorted({t["archive"] for t in tests}):
            arc = a.cache / name
            if arc.exists() and sha256(arc.read_bytes()) == ARCHIVES[name]["sha256"]:
                continue
            err = fetch(a.cache, name)
            if err:
                print(f"  ✗ {err}", file=sys.stderr)

    roms = ["etos", "tos"] if a.rom == "all" else [a.rom]
    planned = len(tests) * len(roms)
    missing = []
    if "tos" in roms and not (ROOT / ROMS["tos"][0]).exists():
        roms.remove("tos")
        missing.append(f"{ROMS['tos'][0]} (private ROM): TOS 1.62 pass not run")
    jobs, progs = [], {}
    archive_missing = False
    for t in tests:
        prog, why = load_member(a.cache, t)
        if prog is None:
            missing.append(f"{t['id']}: {why}")
            archive_missing = True
            continue
        progs[t["id"]] = prog
        jobs += [(t, r) for r in roms]

    def run(job):
        t, r = job
        return t, r, capture(progs[t["id"]], t, r)

    failed, ran = [], 0
    with ThreadPoolExecutor(max_workers=min(6, os.cpu_count() or 2)) as ex:
        for t, r, (ppm, err) in ex.map(run, jobs):
            ran += 1
            label = f"{t['id']:6s} {ROMS[r][0]:20s} [{t['ref_kind']}]"
            if ppm is None:
                failed.append(t["id"]); print(f"  ✗ {label} {err}"); continue
            ref = REF_DIR / f"{t['id']}.png"
            if a.record and r == "etos":
                write_png(ppm, ref)
                print(f"  recorded {ref.relative_to(ROOT)}")
                continue
            if not ref.exists():
                failed.append(t["id"]); print(f"  ✗ {label} reference {ref.name} missing"); continue
            diff, total, _ = compare(ppm, ref, crop="buffer")
            if diff:
                failed.append(t["id"])
                print(f"  ✗ {label} {diff} px differ from {ref.name}   ({ppm.relative_to(ROOT)})")
            else:
                print(f"  OK {label} 0 px / {total}")

    print("ÉCHELLE : " + " · ".join(f"{k} {sum(t['ref_kind'] == k for t in tests)}"
                                    for k in ("hardware", "hatari")))
    if a.photos:
        photo_report(a.cache)
    report_cases(ran, planned - ran)
    if failed:
        print(f"✗ {len(set(failed))} test(s) failed: {', '.join(sorted(set(failed)))}")
        return 1
    if missing:
        for m in missing:
            print(f"  NOT RUN — {m}")
        if archive_missing and a.cache.resolve() == DEFAULT_CACHE.resolve():
            print("✗ archive(s) versionnée(s) absente(s) ou altérée(s) dans disks/etalons/cyprian : "
                  "dépôt amputé (git checkout -- disks/etalons/cyprian)")
            return 1
        if ran:
            print("couverture AMPUTÉE : une partie seulement des tests ou des ROM a tourné")
        print("Archives hors du dépôt : python3 tools/run_cyprian_blitter.py --cache DIR --fetch "
              "(exxosforum.co.uk, fil t=79, empreintes vérifiées)")
        return EXIT_SKIPPED
    print(f"OK : {len(tests)} tests × {len(roms)} ROM, 0 px")
    return 0


if __name__ == "__main__":
    sys.exit(main())
