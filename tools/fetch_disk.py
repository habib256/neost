#!/usr/bin/env python3
# =============================================================================
#  fetch_disk.py — Récupère une image disquette Atari ST pour les tests NeoST.
#
#  Zone de téléchargement : https://www.planetemu.net/machine/atari-st
#  Utilise « scrapling » (scraper Python) pour analyser la page et trouver le
#  lien, télécharge dans disks/, et dézippe les .st si besoin.
#
#  ⚠ Usage : uniquement pour des logiciels auxquels tu as droit (domaine public,
#  freeware, démos, ou tes propres sauvegardes). Sert à tester l'émulateur.
#
#  Dépendance : pip install scrapling   (sinon fallback urllib pour le download)
#
#  Le serveur n'est pas de confiance : http(s) seulement, réponse et images bornées,
#  jamais d'écrasement dans le dossier visé (un homonyme reçoit un suffixe « -2 »),
#  rien de gardé sans extension d'image. Contrôle : tools/check_fetch_disk.py.
#
#  Exemples :
#    python3 tools/fetch_disk.py https://www.planetemu.net/rom/atari-st-...    # page
#    python3 tools/fetch_disk.py https://.../jeu.zip                            # direct
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
import io, os, re, sys, zipfile, urllib.parse, urllib.request

BASE = "https://www.planetemu.net/machine/atari-st"
DISKS_DIR = os.path.join(os.path.dirname(__file__), "..", "disks")
ETALONS_DIR = os.path.join(DISKS_DIR, "etalons")
IMAGE_EXTS = (".st", ".msa", ".stx")
EXTS = IMAGE_EXTS + (".zip",)
UA = {"User-Agent": "Mozilla/5.0 (NeoST test fetcher)"}
# Le serveur n'est pas de confiance : ce qu'il envoie est borné avant d'être gardé.
MAX_DOWNLOAD = 64 << 20     # réponse HTTP entière
MAX_IMAGE = 8 << 20         # une image disquette (borne de Fdc::loadImage)
MAX_IMAGES = 64             # images extraites d'une archive


def is_http(url):
    return urllib.parse.urlsplit(url).scheme.lower() in ("http", "https")


def is_direct_link(url):
    """Lien direct : le CHEMIN de l'URL finit par une extension connue (« ?dl=1 » ignoré)."""
    return urllib.parse.urlsplit(url).path.lower().endswith(EXTS)


def candidate_links(page_url, hrefs):
    """Liens de téléchargement d'une page, absolus, sans doublon, en http(s) seulement :
    une page ne doit pas faire lire un fichier local (file:) ni un autre protocole."""
    out = []
    for h in hrefs:
        h = str(h)
        low = h.lower()
        if not (urllib.parse.urlsplit(h).path.lower().endswith(EXTS) or "download" in low or "telecharg" in low):
            continue
        link = urllib.parse.urljoin(page_url, h)
        if is_http(link) and link not in out:
            out.append(link)
    return out


def find_download_links(url):
    """Analyse une page planetemu avec scrapling, renvoie les liens candidats."""
    try:
        from scrapling.fetchers import Fetcher
    except ImportError:
        sys.exit("scrapling absent — `pip install scrapling`, ou passe un lien direct.")
    page = Fetcher.get(url, stealthy_headers=True)
    return candidate_links(url, page.css("a::attr(href)") or [])


def image_name(name):
    """Nom de fichier seul d'un membre d'archive ou d'une URL, ou None s'il ne désigne pas
    une image : ni dossier, ni « .. », ni nom réduit à son extension."""
    name = name.replace("\\", "/").rsplit("/", 1)[-1].strip()
    stem, ext = os.path.splitext(name)
    if not stem or stem.startswith(".") or ext.lower() not in IMAGE_EXTS:
        return None
    if any(ord(c) < 32 or c in '<>:"|?*' for c in name):
        return None
    return name


def write_new(dest_dir, name, data):
    """Écrit `data` sous `name` sans JAMAIS remplacer un fichier présent : un homonyme
    reçoit un suffixe « -2 », « -3 »… Le dossier visé contient des références de test."""
    stem, ext = os.path.splitext(name)
    for n in range(1, 1000):
        out = os.path.join(dest_dir, name if n == 1 else f"{stem}-{n}{ext}")
        try:
            with open(out, "xb") as f:
                f.write(data)
            return out
        except FileExistsError:
            continue
    raise ValueError(f"trop d'homonymes de {name}")


def download(url, dest_dir):
    if not is_http(url):
        raise ValueError(f"URL refusée (http ou https attendu) : {url}")
    print(f"  ↓ {url}")
    req = urllib.request.Request(url, headers=UA)
    with urllib.request.urlopen(req, timeout=60) as resp:
        data = resp.read(MAX_DOWNLOAD + 1)
        disposition = resp.headers.get_filename()
    if len(data) > MAX_DOWNLOAD:
        raise ValueError(f"réponse de plus de {MAX_DOWNLOAD >> 20} Mo")
    # zip → extrait les images disquette
    if data[:2] == b"PK":
        zf = zipfile.ZipFile(io.BytesIO(data))
        got = []
        for info in zf.infolist():
            name = None if info.is_dir() else image_name(info.filename)
            if not name:
                continue
            if info.file_size > MAX_IMAGE:
                print(f"  (ignoré : {info.filename} annonce {info.file_size} octets)")
                continue
            with zf.open(info) as member:           # la taille annoncée peut mentir
                image = member.read(MAX_IMAGE + 1)
            if len(image) > MAX_IMAGE:
                print(f"  (ignoré : {info.filename} dépasse {MAX_IMAGE >> 20} Mo)")
                continue
            got.append(write_new(dest_dir, name, image))
            if len(got) == MAX_IMAGES:
                break
        return got
    # Image directe : le nom vient de Content-Disposition, sinon du chemin de l'URL. Sans
    # extension d'image (page d'erreur servie en 200, « download.php »), rien n'est gardé.
    path = urllib.parse.unquote(urllib.parse.urlsplit(url).path)
    name = image_name(disposition or "") or image_name(path)
    if not name:
        raise ValueError("la réponse n'est ni un zip ni une image .st/.msa/.stx")
    if len(data) > MAX_IMAGE:
        raise ValueError(f"image de plus de {MAX_IMAGE >> 20} Mo")
    return [write_new(dest_dir, name, data)]


def main():
    if len(sys.argv) < 2:
        sys.exit(f"usage: {sys.argv[0]} [--dest DIR] <url planetemu | lien direct>\n"
                 f"zone planetemu : {BASE}")
    dest = DISKS_DIR
    args = sys.argv[1:]
    if args[0] == "--dest":
        if len(args) < 3:
            sys.exit(f"usage: {sys.argv[0]} --dest DIR <url>")
        dest = args[1]
        args = args[2:]
    url = args[0]
    os.makedirs(dest, exist_ok=True)
    targets = [url] if is_direct_link(url) else find_download_links(url)
    if not targets:
        sys.exit("aucun lien de téléchargement trouvé sur la page.")
    saved = []
    for t in targets:
        try:
            saved += download(t, dest)
            if saved:
                break          # un disque suffit
        except Exception as e:  # noqa
            print(f"  (échec {t}: {e})")
    if not saved:
        sys.exit("rien de récupéré.")
    print("Images montables dans NeoST (Disk Library) :")
    for s in saved:
        print("  ", os.path.relpath(s))


if __name__ == "__main__":
    main()
