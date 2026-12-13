#!/usr/bin/env python3
"""Deux archives PRIVÉES : les ROM (neost_firm.zip) et les médias des tests (neost_test_media.zip).

Les chemins y sont relatifs à la racine du dépôt : « unzip ARCHIVE -d DÉPÔT » remet tout en
place et réarme les étalons, diagnostics et parties qui se sautent sans ces fichiers. Chaque
archive porte SHA256SUMS.txt et LISEZMOI.txt.

Ni l'une ni l'autre ne se publie : TOS et ROM du clavier sont à Atari, les ROM MT-32 à Roland,
les jeux à leurs éditeurs. Le script refuse d'écrire dans un dépôt Git.

  python3 tools/make_private_archives.py                   # les deux, dans ~/NeoST-archives
  python3 tools/make_private_archives.py --only firm --out DIR
  python3 tools/make_private_archives.py --check           # relit les archives et leurs sommes
  python3 tools/make_private_archives.py --falcon-corpus DIR   # joint les archives du corpus Falcon

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
import argparse
import hashlib
import json
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KEYBOARD_ROM_SHA = "b2c5c61bac3dbd563206ddf4a4bca14db6d95575fe6892e59fff621e5205311f"
# Déjà compressés : les recompresser ne gagne rien.
STORED = {".zip", ".7z", ".lzh", ".gz", ".png", ".jpg", ".tgz"}
# Arbres dont les bancs ont besoin en entier. disks/LGD (collection) et extern/datasheets
# (documents) n'en sont pas.
MEDIA = ["disks/etalons", "disks/st", "disks/stx", "disks/midi", "disks/tools", "disks/fuzion", "carts", "hd", "roms/mt32"]


def files_under(rel):
    base = ROOT / rel
    if base.is_symlink():
        return []
    if base.is_file():
        return [rel]
    return sorted(p.relative_to(ROOT).as_posix() for p in base.rglob("*")
                  if p.is_file() and not p.is_symlink() and p.name != ".DS_Store" and not p.name.startswith("._"))


def firmware():
    """(nom dans l'archive, fichier) : tous les TOS, EmuTOS, et la ROM du processeur du clavier."""
    out = {p.relative_to(ROOT).as_posix(): p for p in sorted((ROOT / "roms").iterdir())
           if p.is_file() and p.suffix.lower() == ".img"}
    for rel in ("roms/ikbd.rom", "roms/IKBD.ROM", "extern/mistery/ikbd/rom/IKBD.ROM"):
        p = ROOT / rel
        if p.is_file():
            if hashlib.sha256(p.read_bytes()).hexdigest() != KEYBOARD_ROM_SHA:
                sys.exit(f"{rel}: empreinte inattendue pour la ROM du clavier")
            out["roms/ikbd.rom"] = p
            break
    else:
        print("ROM du clavier absente (roms/ikbd.rom, ou tools/setup_silicon_refs.sh)", file=sys.stderr)
    return out


def media(corpus):
    out = {}
    for rel in MEDIA + [p.relative_to(ROOT).as_posix() for p in sorted((ROOT / "disks").iterdir()) if p.is_file()]:
        for f in files_under(rel):
            if Path(f).name != ".DS_Store":
                out[f] = ROOT / f
    if corpus:
        for p in sorted((corpus / "archives").iterdir()):
            if p.is_file() and not p.name.endswith(".extracted"):
                out[f"falcon-corpus/archives/{p.name}"] = p
    return out


def missing():
    """Médias cités par les manifestes et absents d'ici."""
    want = {e["disk"] for e in json.loads((ROOT / "tools/etalons.json").read_text())["etalons"] if e.get("disk")}
    for r in json.loads((ROOT / "tests/replays/replays.json").read_text())["replays"]:
        want.add(r["disk"])
        want.update(d for _, d in r.get("swaps", []))
        if r.get("disk_b"):
            want.add(r["disk_b"])
    return sorted(w for w in want if not (ROOT / w).exists())


README = {
    "firm": "ROM pour NeoST : TOS d'Atari, EmuTOS (GPL) et ROM du processeur du clavier (HD6301V1).\n",
    "media": "Médias des tests de NeoST : disquettes, cartouches, disques durs, séquenceurs, ROM MT-32.\n"
             "falcon-corpus/ : archives du corpus Falcon ; python3 tools/run_falcon_demos.py --corpus DIR\n"
             "après extraction par --fetch DIR, DIR contenant ce dossier archives/.\n",
}
PRIVATE = ("\nUSAGE PRIVÉ, NE PAS PUBLIER. Extraire à la racine du dépôt : unzip ARCHIVE -d DÉPÔT\n"
           "Sommes : SHA256SUMS.txt. Fabriqué par tools/make_private_archives.py.\n")


def write(path, kind, entries):
    tmp = path.with_suffix(".tmp")
    sums = []
    with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, src in entries.items():
            data = src.read_bytes()
            sums.append(f"{hashlib.sha256(data).hexdigest()}  {name}\n")
            info = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0))      # archive reproductible
            info.external_attr = 0o644 << 16
            info.compress_type = zipfile.ZIP_STORED if src.suffix.lower() in STORED else zipfile.ZIP_DEFLATED
            z.writestr(info, data)
        for name, text in (("SHA256SUMS.txt", "".join(sums)), ("LISEZMOI.txt", README[kind] + PRIVATE)):
            info = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, text)
    tmp.replace(path)
    print(f"{path} : {len(entries)} fichiers, {path.stat().st_size / 1e6:.1f} Mo")


def check(path):
    with zipfile.ZipFile(path) as z:
        lines = z.read("SHA256SUMS.txt").decode().splitlines()
        bad = [l[66:] for l in lines if hashlib.sha256(z.read(l[66:])).hexdigest() != l[:64]]
        extra = set(z.namelist()) - {l[66:] for l in lines} - {"SHA256SUMS.txt", "LISEZMOI.txt"}
    print(f"{path.name} : {len(lines)} sommes, {len(bad)} fausse(s), {len(extra)} fichier(s) hors liste")
    return not bad and not extra


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--out", type=Path, default=Path.home() / "NeoST-archives")
    ap.add_argument("--only", choices=("firm", "media"))
    ap.add_argument("--falcon-corpus", type=Path)
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    names = {"firm": "neost_firm.zip", "media": "neost_test_media.zip"}
    kinds = [a.only] if a.only else list(names)
    if a.check:
        return 0 if all([check(a.out / names[k]) for k in kinds]) else 1
    a.out.mkdir(parents=True, exist_ok=True)
    if subprocess.run(["git", "-C", str(a.out), "rev-parse", "--is-inside-work-tree"],
                      capture_output=True, text=True).stdout.strip() == "true":
        ap.error("--out est dans un dépôt Git : ces archives ne se publient pas")
    for k in kinds:
        write(a.out / names[k], k, firmware() if k == "firm" else media(a.falcon_corpus))
    for m in missing() if "media" in kinds else []:
        print(f"absent d'ici : {m}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
