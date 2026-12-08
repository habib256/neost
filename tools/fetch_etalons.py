#!/usr/bin/env python3
# =============================================================================
#  fetch_etalons.py — Rapatrie les disques freeware listés dans etalons.json.
#
#  Usage :
#    python3 tools/fetch_etalons.py           # tout
#    python3 tools/fetch_etalons.py cuddly_demos union_demo
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
import io
import json
import os
import sys
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MANIFEST = Path(__file__).resolve().parent / "etalons.json"
UA = {"User-Agent": "Mozilla/5.0 (NeoST etalon fetcher)"}
MAX_DOWNLOAD = 64 << 20     # réponse HTTP entière
MAX_IMAGE = 8 << 20         # une image disquette (borne de Fdc::loadImage)


def download_zip_member(url: str, member: str, dest: Path) -> None:
    print(f"  ↓ {url}")
    req = urllib.request.Request(url, headers=UA)
    # Mêmes bornes que fetch_disk.py : le serveur n'est pas de confiance (réponse de 64 Mo
    # au plus, image de 8 Mo au plus sur sa taille réelle).
    with urllib.request.urlopen(req, timeout=90) as resp:
        data = resp.read(MAX_DOWNLOAD + 1)
    if len(data) > MAX_DOWNLOAD:
        raise RuntimeError(f"réponse de plus de {MAX_DOWNLOAD >> 20} Mo")
    if data[:2] != b"PK":
        raise RuntimeError("archive ZIP attendue")
    zf = zipfile.ZipFile(io.BytesIO(data))
    names = {n.lower(): n for n in zf.namelist()}
    key = member.lower()
    if key not in names:
        raise RuntimeError(f"{member} absent de l'archive ({zf.namelist()[:5]}…)")
    with zf.open(names[key]) as source:
        image = source.read(MAX_IMAGE + 1)
    if len(image) > MAX_IMAGE:
        raise RuntimeError(f"{member} dépasse {MAX_IMAGE >> 20} Mo")
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_bytes(image)
    print(f"  → {dest.relative_to(ROOT)}")


def images_in(folder: Path) -> set:
    return {p for p in folder.glob("*") if p.is_file() and p.suffix.lower() in (".st", ".msa", ".stx")}


def adopt_download(dest: Path, before: set) -> bool:
    """Donne à l'image que fetch_disk.py vient d'écrire le nom attendu par le manifeste.
    Seul un fichier absent de `before` est renommé : prendre la première image du dossier
    renommait un AUTRE étalon, déjà présent, quand le téléchargement n'avait rien écrit
    sous une extension reconnue."""
    if dest.exists():
        return True
    new = sorted(images_in(dest.parent) - before)
    if not new:
        return False
    new[0].rename(dest)
    try:
        print(f"  → renommé en {dest.relative_to(ROOT)}")
    except ValueError:
        print(f"  → renommé en {dest}")
    return True


def fetch_entry(entry: dict) -> bool:
    fetch = entry.get("fetch")
    if not fetch:
        return True
    dest = ROOT / entry["disk"]
    if dest.exists():
        print(f"[skip] {entry['id']} : {dest.relative_to(ROOT)} déjà présent")
        return True
    url = fetch.get("url")
    if not url:
        print(f"[skip] {entry['id']} : pas d'URL directe ({fetch.get('hint', '')})")
        return False
    if "member" in fetch:
        download_zip_member(url, fetch["member"], dest)
        return True
    # fallback : délègue à fetch_disk.py (planetemu / lien direct)
    import subprocess
    dest_dir = str(dest.parent)
    dest.parent.mkdir(parents=True, exist_ok=True)
    before = images_in(dest.parent)
    r = subprocess.run([sys.executable, str(ROOT / "tools" / "fetch_disk.py"),
                        "--dest", dest_dir, url], check=False)
    if r.returncode != 0:
        print(f"[échec] {entry['id']} — {fetch.get('hint', 'téléchargement manuel requis')}")
        return False
    return adopt_download(dest, before)


def main() -> int:
    data = json.loads(MANIFEST.read_text(encoding="utf-8"))
    want = set(sys.argv[1:]) if len(sys.argv) > 1 else None
    # Un ID inconnu ne doit pas rendre 0 sans avoir rien rapatrié.
    unknown = sorted((want or set()) - {e["id"] for e in data["etalons"]})
    if unknown:
        print("ID inconnu(s) : " + ", ".join(unknown), file=sys.stderr)
        return 2
    ok = True
    for entry in data["etalons"]:
        if want and entry["id"] not in want:
            continue
        if not entry.get("fetch"):
            continue
        print(f"[fetch] {entry['id']} — {entry['name']}")
        if not fetch_entry(entry):
            ok = False
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
