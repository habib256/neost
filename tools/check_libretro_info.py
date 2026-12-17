#!/usr/bin/env python3
# =============================================================================
#  check_libretro_info.py — le .info du cœur libretro dit-il la même chose que le module ?
#
#  POURQUOI. src/libretro/neost_libretro.info part tel quel dans libretro-core-info
#  (libretro-super/dist/info) : RetroArch l'affiche AVANT de charger le module (nom,
#  version, licence, extensions, micrologiciels). Rien ne le comparait au code : une
#  extension ajoutée à retro_get_system_info, ou une version publiée, pouvait le laisser
#  en arrière sans que rien ne rougisse.
#
#  Vérifie :
#    · les clés du modèle de libretro-core-info (00_example_libretro.info) présentes,
#      valeurs booléennes en "true"/"false", description sur une ligne, 512 caractères au plus ;
#    · display_version == project(NeoST VERSION) de CMakeLists.txt ;
#    · supported_extensions == valid_extensions, corename == library_name,
#      needs_fullpath == need_fullpath (retro_get_system_info, neost_libretro.cpp) ;
#    · supports_no_game vrai ⇔ RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME posé ;
#    · licence : identifiant SPDX, celui que dit packaging/licenses/THIRD-PARTY.txt ;
#    · micrologiciels : firmware_count entrées, chacune optionnelle et livrée (roms/).
#
#  Usage : check_libretro_info.py [--verbose]   (code de sortie 1 si une valeur diverge)
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test (domaine public).
# =============================================================================
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INFO = ROOT / "src" / "libretro" / "neost_libretro.info"
CORE = ROOT / "src" / "libretro" / "neost_libretro.cpp"
CMAKE = ROOT / "CMakeLists.txt"
LICENSES = ROOT / "packaging" / "licenses" / "THIRD-PARTY.txt"

# Clés du modèle de libretro-core-info (dist/info/00_example_libretro.info, relu le
# 2026-12-17) qu'un cœur de bureau renseigne. required_hw_api ne vaut que pour hw_render.
REQUIRED = [
    "display_name", "categories", "authors", "corename", "supported_extensions", "license",
    "permissions", "display_version", "manufacturer", "systemname", "systemid", "database",
    "supports_no_game", "single_purpose", "savestate", "savestate_features", "cheats",
    "input_descriptors", "memory_descriptors", "libretro_saves", "core_options",
    "core_options_version", "load_subsystem", "hw_render", "needs_fullpath", "disk_control",
    "database_match_archive_member", "is_experimental", "firmware_count", "notes", "description",
]
BOOLEANS = ["supports_no_game", "single_purpose", "savestate", "cheats", "input_descriptors",
            "memory_descriptors", "libretro_saves", "core_options", "load_subsystem", "hw_render",
            "needs_fullpath", "disk_control", "database_match_archive_member", "is_experimental"]
SAVESTATE_FEATURES = {"basic", "serialized", "deterministic"}


def parse_info(text: str) -> tuple[dict[str, str], list[str]]:
    values, errors = {}, []
    for n, line in enumerate(text.splitlines(), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        # Chaîne entre guillemets, ou entier nu (firmware_count = 4, comme dans libretro-core-info).
        m = re.fullmatch(r'([a-z0-9_]+) = (?:"([^"]*)"|(\d+))', line)
        if not m:
            errors.append(f"ligne {n} illisible : {line!r}")
            continue
        if m.group(1) in values:
            errors.append(f"clé {m.group(1)} répétée (ligne {n})")
        values[m.group(1)] = m.group(2) if m.group(2) is not None else m.group(3)
    return values, errors


def system_info(cpp: str) -> dict[str, str]:
    body = re.search(r"retro_get_system_info\(retro_system_info\* info\) \{(.*?)\n\}", cpp, re.S)
    if not body:
        return {}
    out = {}
    for key, val in re.findall(r'info->(\w+) = ("[^"]*"|\w+);', body.group(1)):
        out[key] = val.strip('"')
    return out


def main() -> int:
    verbose = "--verbose" in sys.argv
    info, errors = parse_info(INFO.read_text(encoding="utf-8"))
    cpp = CORE.read_text(encoding="utf-8")
    sysinfo = system_info(cpp)

    for key in REQUIRED:
        if key not in info:
            errors.append(f"clé absente : {key}")
    for key in BOOLEANS:
        if key in info and info[key] not in ("true", "false"):
            errors.append(f"{key} = {info[key]!r} : attendu \"true\" ou \"false\"")
    if info.get("savestate_features") not in SAVESTATE_FEATURES:
        errors.append(f"savestate_features = {info.get('savestate_features')!r} hors de {sorted(SAVESTATE_FEATURES)}")
    desc = info.get("description", "")
    if len(desc) > 512:
        errors.append(f"description de {len(desc)} caractères (512 au plus, modèle de libretro-core-info)")

    m = re.search(r"project\s*\(\s*NeoST\s+VERSION\s+(\d+\.\d+(?:\.\d+)?)", CMAKE.read_text(encoding="utf-8"), re.S)
    version = m.group(1) if m else None
    if info.get("display_version") != version:
        errors.append(f"display_version = {info.get('display_version')!r}, CMakeLists.txt dit {version!r}")

    if not sysinfo:
        errors.append("retro_get_system_info introuvable dans neost_libretro.cpp")
    else:
        if info.get("supported_extensions") != sysinfo.get("valid_extensions"):
            errors.append("supported_extensions ≠ valid_extensions de retro_get_system_info : "
                          f"{info.get('supported_extensions')!r} / {sysinfo.get('valid_extensions')!r}")
        if info.get("corename") != sysinfo.get("library_name"):
            errors.append(f"corename {info.get('corename')!r} ≠ library_name {sysinfo.get('library_name')!r}")
        if info.get("needs_fullpath") != sysinfo.get("need_fullpath"):
            errors.append(f"needs_fullpath {info.get('needs_fullpath')!r} ≠ need_fullpath {sysinfo.get('need_fullpath')!r}")
    no_game = re.search(r"bool noGame = (true|false);\s*cb\(RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME", cpp)
    if not no_game or info.get("supports_no_game") != no_game.group(1):
        errors.append(f"supports_no_game {info.get('supports_no_game')!r} ≠ SET_SUPPORT_NO_GAME du module")

    # Licence : SPDX, et la même que celle annoncée pour NeoST dans THIRD-PARTY.txt.
    licence = LICENSES.read_text(encoding="utf-8")
    spdx = None
    if re.search(r"GNU General Public License version 3 or later", licence):
        spdx = "GPL-3.0-or-later"
    if not spdx or info.get("license") != spdx:
        errors.append(f"license = {info.get('license')!r}, THIRD-PARTY.txt donne {spdx!r} (identifiant SPDX)")

    try:
        count = int(info.get("firmware_count", "-1"))
    except ValueError:
        count = -1
    if count < 0:
        errors.append("firmware_count illisible")
    for i in range(max(count, 0)):
        path = info.get(f"firmware{i}_path")
        if not path or f"firmware{i}_desc" not in info:
            errors.append(f"firmware{i} : chemin ou description absent")
            continue
        if info.get(f"firmware{i}_opt") != "true":
            errors.append(f"firmware{i} ({path}) : le module démarre sans, il doit être optionnel")
        # EmuTOS : libre, livré avec le paquet. Un TOS Atari (tos.img) n'est jamais livré.
        if Path(path).name.startswith("etos") and not (ROOT / "roms" / Path(path).name).exists():
            errors.append(f"firmware{i} : {path} n'est pas livré dans roms/")
    extra = [k for k in info if re.fullmatch(r"firmware(\d+)_\w+", k) and int(re.match(r"firmware(\d+)", k).group(1)) >= count]
    if extra:
        errors.append(f"entrées de micrologiciel au-delà de firmware_count : {extra}")

    if verbose:
        for k in REQUIRED:
            print(f"  {k:30} {info.get(k, '—')[:70]}")
    if errors:
        for e in errors:
            print(f"  ✗ {e}", file=sys.stderr)
        return 1
    print(f"neost_libretro.info OK ({len(info)} clés, version {version})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
