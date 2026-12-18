#!/usr/bin/env python3
# =============================================================================
#  stage_web_data.py — fichiers de la page web servis à côté d'elle (0.7.8)
#
#  Jusqu'à la 0.7.7, ROM, disquettes, banque MIDI et bruits du lecteur partaient dans
#  index.data (--preload-file) : 10,9 Mo compressés téléchargés avant le premier écran.
#  Ils sont maintenant copiés dans wasm/data/ et la page ne télécharge que ce qu'il lui
#  faut (web/shell.html, neostFiles). Deux étapes, appelées par CMakeLists.txt :
#
#    stage    : copie la liste (« source<TAB>chemin FS » ou « =chemin déjà servi dans
#               wasm/ ») dans wasm/data/, RETIRE de wasm/data/ tout ce qui n'y figure
#               plus (un build public après un build local n'y laisse aucune ROM Atari),
#               et écrit le manifeste : URL versionnée par l'empreinte, taille, SHA-256,
#               CRC-32 et, pour une ROM, ses 0x30 premiers octets (choix du TOS d'un
#               modèle, main_web.cpp, pickBootRom). Réécrit seulement s'il change : il est
#               une dépendance du lien de neost-web.
#    finalize : après le lien, injecte le manifeste dans wasm/index.html et versionne
#               index.js et index.wasm (?v=empreinte) : GitHub Pages sert avec max-age=600,
#               une page récente ne doit pas reprendre un module ancien du cache.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
import argparse
import hashlib
import json
import os
import re
import shutil
import sys
import urllib.parse
import zlib

ROM_EXT = re.compile(r"\.(img|rom|tos|bin)$", re.I)


def digest(path):
    h = hashlib.sha256()
    crc = 0
    with open(path, "rb") as f:
        head = f.read(0x30)
        h.update(head)
        crc = zlib.crc32(head, crc)
        while True:
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
            crc = zlib.crc32(b, crc)
    return h.hexdigest(), crc & 0xFFFFFFFF, head


# ROM du processeur du clavier (HD6301V1) : privée, jamais servie, même posée dans roms/ (un
# build local liste toute la racine de roms/). Reconnue comme dans le cœur (Ikbd::isMcuRom) :
# 4 096 octets et ce CRC-32 ; la page la demande à l'utilisateur (web/shell.html).
IKBD_ROM_SIZE = 4096
IKBD_ROM_CRC = 0x0296915D


def is_keyboard_rom(path):
    if os.path.getsize(path) != IKBD_ROM_SIZE:
        return False
    with open(path, "rb") as f:
        return zlib.crc32(f.read()) & 0xFFFFFFFF == IKBD_ROM_CRC


def same_file(src, dst):
    try:
        a, b = os.stat(src), os.stat(dst)
    except OSError:
        return False
    return a.st_size == b.st_size and int(a.st_mtime) == int(b.st_mtime)


def drop_links(base, dst):
    p = base
    for part in os.path.relpath(dst, base).split(os.sep):
        p = os.path.join(p, part)
        if os.path.islink(p):
            os.remove(p)
            return


def stage(args):
    data_dir = os.path.abspath(args.data_dir)
    wasm_dir = os.path.abspath(args.wasm_dir)
    # Les copies vont toujours dans wasm/data/ ; le ménage parcourt --data-dir. Deux
    # dossiers différents (ou le même par un lien symbolique, comparé sans realpath)
    # effaçaient tout ce qui venait d'être copié : manifeste plein, wasm/data/ vide.
    if os.path.realpath(data_dir) != os.path.realpath(os.path.join(wasm_dir, "data")):
        sys.exit(f"stage_web_data: --data-dir doit être {os.path.join(wasm_dir, 'data')} : {data_dir}")
    entries = {}
    with open(args.list, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                continue
            if line.startswith("="):
                rel = line[1:]
                src = os.path.join(wasm_dir, rel)
                entries[rel] = (src, rel, None)
                continue
            src, fs_path = line.split("\t")
            if not fs_path.startswith("/") or ".." in fs_path.split("/"):
                sys.exit(f"stage_web_data: chemin FS invalide : {fs_path}")
            rel = "data" + fs_path
            entries[fs_path] = (src, rel, os.path.join(wasm_dir, rel))
    keep = set()
    manifest = {}
    for key, (src, rel, dst) in sorted(entries.items()):
        if not os.path.isfile(src):
            sys.exit(f"stage_web_data: fichier absent : {src}")
        if is_keyboard_rom(src):
            print(f"stage_web_data: {src} est la ROM du clavier : jamais servie (la page la demande)")
            continue
        if dst:
            # Un lien sur le chemin (fichier ou dossier posé dans wasm/data/) est retiré avant
            # la copie : copy2 écrivait AU TRAVERS, dans le fichier de l'utilisateur hors de l'arbre.
            drop_links(os.path.join(wasm_dir, "data"), dst)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            if not same_file(src, dst):
                shutil.copy2(src, dst)
            keep.add(os.path.realpath(dst))
            src = dst
        sha, crc, head = digest(src)
        e = {"url": urllib.parse.quote(rel) + "?v=" + sha[:16], "size": os.path.getsize(src),
             "sha256": sha, "crc32": crc}
        if key.startswith("/roms/") and key.count("/") == 2 and ROM_EXT.search(key):
            e["head"] = head.hex()
        manifest[key] = e
    # Ce qui n'est plus dans la liste quitte wasm/data/ (ROM locales après un build public).
    if os.path.isdir(data_dir):
        for root, dirs, files in os.walk(data_dir, topdown=False):
            # Le lien lui-même est retiré, jamais sa cible : un lien posé dans wasm/data/ vers
            # une image de l'utilisateur effaçait cette image, hors de l'arbre.
            for n in files:
                p = os.path.join(root, n)
                if os.path.realpath(p) not in keep:
                    os.remove(p)
            for d in dirs:
                p = os.path.join(root, d)
                if os.path.islink(p):
                    os.remove(p)
                elif not os.listdir(p):
                    os.rmdir(p)
    text = json.dumps({"files": manifest}, sort_keys=True, separators=(",", ":"))
    old = None
    if os.path.exists(args.manifest):
        with open(args.manifest, encoding="utf-8") as f:
            old = f.read()
    if old != text:
        with open(args.manifest, "w", encoding="utf-8") as f:
            f.write(text)
    print(f"stage_web_data: {len(manifest)} fichiers dans le manifeste")


def short_hash(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()[:16]


def finalize(args):
    html_path = args.html
    wasm_dir = os.path.dirname(os.path.abspath(html_path))
    with open(html_path, encoding="utf-8") as f:
        html = f.read()
    with open(args.manifest, encoding="utf-8") as f:
        manifest = f.read()
    # Littéral JS sûr dans un <script> : ni « </ » ni séparateurs de ligne Unicode.
    js = manifest.replace("</", "<\\/").replace("\u2028", "\\u2028").replace("\u2029", "\\u2029")
    html, n1 = re.subn(r"""(["'])@NEOST_MANIFEST@\1""", lambda m: js, html)
    wasm_url = "index.wasm?v=" + short_hash(os.path.join(wasm_dir, "index.wasm"))
    html, n2 = re.subn(r"""(["'])@NEOST_WASM_URL@\1""", lambda m: json.dumps(wasm_url), html)
    js_url = "index.js?v=" + short_hash(os.path.join(wasm_dir, "index.js"))
    html, n3 = re.subn(r"""src=(["']?)index\.js\1(?=[\s>])""", lambda m: f'src="{js_url}"', html)
    if (n1, n2, n3) != (1, 1, 1):
        sys.exit(f"stage_web_data: marques introuvables dans {html_path} "
                 f"(manifeste {n1}, wasm {n2}, script {n3})")
    with open(html_path, "w", encoding="utf-8") as f:
        f.write(html)
    print(f"stage_web_data: {html_path} versionné ({js_url}, {wasm_url})")


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("stage")
    s.add_argument("--list", required=True)
    s.add_argument("--wasm-dir", required=True)
    s.add_argument("--data-dir", required=True)
    s.add_argument("--manifest", required=True)
    f = sub.add_parser("finalize")
    f.add_argument("--html", required=True)
    f.add_argument("--manifest", required=True)
    args = ap.parse_args()
    stage(args) if args.cmd == "stage" else finalize(args)


if __name__ == "__main__":
    main()
