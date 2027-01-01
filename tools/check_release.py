#!/usr/bin/env python3
# =============================================================================
#  check_release.py — la VERSION dit-elle la même chose partout ? (chantier A37)
#
#  POURQUOI. L'audit relevait trois symptômes d'une seule cause — rien ne vérifiait
#  la cohérence des numéros de version : trois tags posés le même jour (0.5 → 0.5.2
#  le 2026-08-10), une **0.5.3 sautée sans une ligne pour le dire**, et un binaire
#  qui peut annoncer une version différente de celle du dépôt (`NEOST_VERSION_STR`
#  est une variable de CACHE CMake : après un bump, sans `-DNEOST_VERSION_STR=<ver>`,
#  `--version` MENT — c'est écrit dans CLAUDE.md, et ça ne s'attrapait qu'à l'œil).
#
#  Ce contrôle vérifie, et rien d'autre :
#    1. CMakeLists `project(... VERSION x.y.z)` == « Version courante » du CHANGELOG ;
#    2. == la plus récente en-tête de release du CHANGELOG (`## x.y.z — …`) ;
#    3. les releases du CHANGELOG ne SAUTENT pas de numéro de patch sans qu'une
#       ligne de la section « Numéros sautés » le justifie ;
#    3 bis. l'index « Versions archivées » du CHANGELOG et les titres `## x.y.z` des
#       archives nomment les mêmes versions, dans les mêmes fichiers ;
#    4. le bandeau du README (« Latest release **x.y.z** (date) », ses notes et la
#       ligne des états sauvegardés) nomme cette dernière release, et
#       docs/release-notes/x.y.z.md existe (le bandeau annonçait encore la 0.7.7
#       au lendemain de la 0.7.8).
#
#  Il ne pose PAS de tag et ne publie rien : taguer est une décision de mainteneur.
#  Il garantit seulement qu'au moment de la poser, elle porte sur des chiffres qui
#  disent tous la même chose.
#
#  OÙ SONT LES RELEASES (depuis le 2027-01-01). CHANGELOG.md ne garde que la version
#  courante et ce qui la suit ; les versions closes sont archivées telles quelles sous
#  docs/archive/CHANGELOG_*.md, une série par fichier. Les points 1 et 2 se lisent donc
#  dans CHANGELOG.md seul (la version courante doit y avoir son en-tête), le point 3 sur
#  CHANGELOG.md ET ses archives : le compte des releases et la recherche des trous
#  portent sur les mêmes en-têtes qu'avant l'archivage. La section « Numéros de
#  version sautés » et l'index « Versions archivées » restent dans CHANGELOG.md.
#
#  Usage : check_release.py [--verbose]   (code de sortie 1 si un numéro diverge)
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test (domaine public).
# =============================================================================
from __future__ import annotations

import datetime
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CMAKE = ROOT / "CMakeLists.txt"
CHANGELOG = ROOT / "CHANGELOG.md"
README = ROOT / "README.md"
NOTES = ROOT / "docs" / "release-notes"

REL_HEADING = re.compile(r"^## (\d+\.\d+(?:\.\d+)?)(?=\s|$)", re.M)

# Versions closes, archivées hors de CHANGELOG.md (une série par fichier).
ARCHIVES = ROOT / "docs" / "archive"
ARCHIVE_GLOB = "CHANGELOG_*.md"
INDEX_TITLE = "## Versions archivées"
INDEX_LINK = re.compile(r"\[(\d+\.\d+(?:\.\d+)?)\]\(docs/archive/(CHANGELOG_[^)#\s]+\.md)(?:#[^)\s]*)?\)")


def parts(v: str) -> tuple[int, ...]:
    return tuple(int(x) for x in v.split("."))


SKIPPED_TITLE = "## Numéros de version sautés"


def undocumented(holes: list[str], chlog: str) -> list[str]:
    """Trous de numérotation que la section « Numéros de version sautés » ne nomme pas.

    La seule PRÉSENCE de la section suffisait : créée pour 0.5.3, elle excusait ensuite
    tout numéro sauté, et ce contrôle ne pouvait plus échouer. Chaque trou doit y figurer."""
    section = section_body(chlog, SKIPPED_TITLE)
    return [h for h in holes if not re.search(r"(?<![\w.])" + re.escape(h) + r"(?!\w|\.\d)", section)]


def visible(text: str) -> str:
    return re.sub(r"<!--.*?-->", "", text, flags=re.S)


def section_body(text: str, title: str) -> str:
    match = re.search(r"^" + re.escape(title) + r"[ \t]*$", visible(text), re.M)
    return re.split(r"^## ", match.string[match.end():], maxsplit=1, flags=re.M)[0] if match else ""


def archived_releases() -> dict[str, list[str]]:
    """En-têtes « ## x.y.z » de chaque archive docs/archive/CHANGELOG_*.md, par nom de fichier."""
    if not ARCHIVES.is_dir():
        return {}
    return {p.name: REL_HEADING.findall(visible(p.read_text(encoding="utf-8")))
            for p in sorted(ARCHIVES.glob(ARCHIVE_GLOB))}


def archive_errors(chlog: str, live: list[str], archived: dict[str, list[str]]) -> list[str]:
    """Écarts entre l'index « Versions archivées » du CHANGELOG et les en-têtes des archives.

    Le contrôle des numéros sautés porte sur TOUTES les releases, archivées comprises. Une archive
    retirée, renommée ou tronquée ferait disparaître ses versions du compte sans bruit, et avec elles
    les trous qu'elles bornent : tant que tout tenait dans un fichier, ce risque n'existait pas. L'index,
    resté dans CHANGELOG.md, nomme donc chaque version archivée et son fichier ; les deux listes doivent
    coïncider, et une version ne vit qu'à un endroit."""
    section = section_body(chlog, INDEX_TITLE)
    errors, indexed, found = [], {}, {}
    for ver, name in INDEX_LINK.findall(section):
        if ver in indexed:
            errors.append(f"l'index « Versions archivées » nomme deux fois la {ver}")
        indexed[ver] = name
    for name, versions in archived.items():
        for ver in versions:
            if ver in found:
                errors.append(f"la {ver} a deux en-têtes dans les archives ({found[ver]} et {name})")
            found[ver] = name
    for ver in live:
        if ver in found:
            errors.append(f"la {ver} a son en-tête dans CHANGELOG.md ET dans docs/archive/{found[ver]}")
    for ver, name in indexed.items():
        if found.get(ver) != name:
            errors.append(f"l'index « Versions archivées » renvoie la {ver} à docs/archive/{name}, "
                          f"qui ne porte pas d'en-tête « ## {ver} »")
    for ver, name in found.items():
        if ver not in indexed:
            errors.append(f"docs/archive/{name} porte « ## {ver} », absente de l'index "
                          "« Versions archivées » du CHANGELOG")
    return errors


MONTHS = ("January", "February", "March", "April", "May", "June", "July", "August",
          "September", "October", "November", "December")


def readme_errors(readme: str, top: str, date: str | None, notes: set[str]) -> list[str]:
    """Écarts du bandeau du README avec la dernière release du CHANGELOG.

    `date` est la date ISO de l'en-tête du CHANGELOG (None si elle n'en porte pas) ;
    `notes` les noms de fichiers de docs/release-notes/."""
    errors = []
    readme = visible(readme)
    banners = list(re.finditer(r"^> Latest release \*\*(\d+\.\d+(?:\.\d+)?)\*\*(?: \(([^)\n]*)\))?", readme, re.M))
    if len(banners) != 1:
        return ["README.md: expected one Latest release banner"]
    m = banners[0]
    title = re.search(r"^# NeoST ([\d.]+)", readme, re.M)
    if title and title[1] != top:
        errors.append("README.md: outdated title")
    if m.group(1) != top:
        errors.append(f"README.md annonce la release {m.group(1)}, la dernière du CHANGELOG est {top}")
    try:
        day = datetime.date.fromisoformat(date or "")
    except ValueError:
        errors.append("CHANGELOG.md: missing or invalid release date")
    else:
        want = f"{day.day} {MONTHS[day.month - 1]} {day.year}"
        if m.group(2) != want:
            errors.append(f"README.md: expected release date {want}")
    banner = readme[m.end():].split("\n\n", 1)[0]
    link = re.search(r"\]\(docs/release-notes/([^)]+)\.md\)", banner)
    if not link or link.group(1) != top:
        errors.append(f"README.md : le bandeau doit renvoyer à docs/release-notes/{top}.md")
    if f"{top}.md" not in notes:
        errors.append(f"docs/release-notes/{top}.md MANQUE (notes de la release, en anglais)")
    states = re.findall(r"^- (\d+\.\d+(?:\.\d+)?) writes \*\*v\d+ save states\*\*", readme, re.M)
    if states != [top]:
        errors.append(f"README.md: expected one save-state entry for {top}")
    return errors


def state_errors(version: str) -> list[str]:
    """Le format d'état annoncé (README, notes) est celui que le code écrit.

    Une fois la version publiée (section « Après la X » en tête du CHANGELOG), ces deux textes décrivent le
    paquet publié : le code peut alors écrire un format plus récent, jamais plus ancien."""
    machine = (ROOT / "src/core/Machine.cpp").read_text(encoding="utf-8")
    m = re.search(r"\bkStateVersion\s*=\s*([1-9]\d*)\s*;", machine)
    if not m:
        return ["src/core/Machine.cpp : kStateVersion INTROUVABLE"]
    code, errors = m.group(1), []
    changelog = (ROOT / "CHANGELOG.md").read_text(encoding="utf-8")
    first = re.search(r"^## (.+)$", changelog, re.M)
    after = bool(first and re.match(rf"Après la {re.escape(version)}\s*$", first.group(1)))
    wrong = lambda announced: int(announced) > int(code) if after else announced != code
    readme = re.search(r"writes \*\*v(\d+) save states\*\*", README.read_text(encoding="utf-8")) if README.exists() else None
    if readme and (not int(readme[1]) or wrong(readme.group(1))):
        errors.append(f"README.md annonce des états v{readme.group(1)}, le code écrit v{code}")
    path = NOTES / f"{version}.md"
    notes = re.search(r"[Ss]aved states now use format (\d+)", path.read_text(encoding="utf-8")) if path.exists() else None
    if not notes:
        errors.append(f"{path.name}: missing save-state format")
    elif readme and notes[1] != readme[1]:
        errors.append("README.md and release notes disagree on the save-state format")
    if notes and wrong(notes.group(1)):
        errors.append(f"docs/release-notes/{version}.md annonce le format {notes.group(1)}, le code écrit {code}")
    return errors


def main() -> int:
    try:
        return check()
    except (OSError, UnicodeError) as exc:
        print(f"Release files: {exc}", file=sys.stderr)
        return 2


def check() -> int:
    verbose = "--verbose" in sys.argv
    cmake = CMAKE.read_text(encoding="utf-8")
    chlog = CHANGELOG.read_text(encoding="utf-8")

    chlog = visible(chlog)
    m = re.search(r"^[ \t]*project\s*\(\s*NeoST\s+VERSION\s+(\d+\.\d+(?:\.\d+)?)(?=\s|\))", cmake, re.M)
    if not m:
        print("✗ CMakeLists.txt : project(NeoST VERSION …) INTROUVABLE", file=sys.stderr)
        return 2
    cmake_ver = m.group(1)

    versions = re.findall(r"Version courante\s*:\s*\*\*(\d+\.\d+(?:\.\d+)?)\*\*", chlog)
    if len(versions) != 1:
        print("✗ CHANGELOG.md : « Version courante : **x.y.z** » INTROUVABLE", file=sys.stderr)
        return 2
    chlog_cur = versions[0]

    # « ## x.y.z — En préparation » : la prochaine version, ouverte au-dessus de la courante
    # avant son bump. Elle n'est pas une release : écartée des comparaisons, mais elle doit
    # être unique, en tête et SUPÉRIEURE à la version de CMakeLists.txt.
    pending = re.findall(r"^## (\d+\.\d+(?:\.\d+)?) — En préparation\s*$", chlog, re.M)
    # La dernière release se lit dans CHANGELOG.md SEUL : la version courante doit y garder son
    # en-tête, une archive ne peut pas la fournir à sa place. Les versions closes, elles, viennent
    # de docs/archive/CHANGELOG_*.md ; le compte et les trous portent sur l'ensemble.
    live = [r for r in REL_HEADING.findall(chlog) if r not in pending]
    if not live:
        print("✗ CHANGELOG.md : aucune en-tête de release « ## x.y.z — … »", file=sys.stderr)
        return 2
    top = live[0]
    archived = archived_releases()
    releases = live + [ver for versions in archived.values() for ver in versions]

    errors = state_errors(cmake_ver)
    after = re.findall(r"^## Après la (.+)$", chlog, re.M)
    if after and after != [top]:
        errors.append("CHANGELOG.md: inconsistent development heading")
    if len(live) != len(set(live)) or any(parts(v) > parts(top) for v in releases):
        errors.append("CHANGELOG.md: duplicate release or newer version below the current one")
    errors += archive_errors(chlog, live, archived)
    if len(pending) > 1:
        errors.append(f"plusieurs sections « En préparation » : {', '.join(pending)}")
    if pending:
        first = REL_HEADING.search(chlog)
        if first and first.group(1) != pending[0]:
            errors.append(f"la section « {pending[0]} — En préparation » doit précéder toutes les releases")
        if parts(pending[0]) <= parts(cmake_ver):
            errors.append(f"« {pending[0]} — En préparation » n'est pas au-delà de CMakeLists ({cmake_ver})")
    if cmake_ver != chlog_cur:
        errors.append(f"CMakeLists dit {cmake_ver}, le CHANGELOG dit « Version courante {chlog_cur} »")
    if cmake_ver != top:
        errors.append(f"CMakeLists dit {cmake_ver}, la dernière release du CHANGELOG est {top}")

    head = re.search(r"^## " + re.escape(top) + r" — .*\((\d{4}-\d{2}-\d{2})\)\s*$", chlog, re.M)
    if not README.is_file():
        errors.append("README.md missing")
    else:
        notes = {p.name for p in NOTES.glob("*.md")} if NOTES.is_dir() else set()
        errors += readme_errors(README.read_text(encoding="utf-8"), top,
                                head.group(1) if head else None, notes)

    # L'APK Android annonce sa version à part (packaging/android/app/build.gradle) : elle
    # était restée à 0.6 pendant quatre releases, sans que rien ne le signale.
    gradle = ROOT / "packaging" / "android" / "app" / "build.gradle"
    if not gradle.is_file():
        errors.append("Android build.gradle missing")
    else:
        text = gradle.read_text(encoding="utf-8")
        names = re.findall(r"^[ \t]*versionName[ \t]+'([^'\n]+)'[ \t]*(?://.*)?$", text, re.M)
        codes = re.findall(r"^[ \t]*versionCode[ \t]+(\d+)[ \t]*(?://.*)?$", text, re.M)
        p = parts(cmake_ver) + (0,) * (3 - len(parts(cmake_ver)))
        expected = p[0] * 10000 + p[1] * 100 + p[2]
        if names != [cmake_ver]:
            errors.append(f"Android: expected one versionName '{cmake_ver}', got {names}")
        if codes != [str(expected)]:
            errors.append(f"Android: expected one versionCode {expected}, got {codes}")

    # Trous de numérotation : 0.5.2 → 0.5.4 est LÉGITIME s'il est expliqué, et une
    # faute s'il ne l'est pas. C'est le cas exact relevé par l'audit.
    skipped_note = SKIPPED_TITLE in chlog
    ordered = sorted({r for r in releases}, key=parts)
    holes = []
    for a, b in zip(ordered, ordered[1:]):
        pa, pb = parts(a), parts(b)
        if len(pa) == 3 and len(pb) == 3 and pa[:2] == pb[:2] and pb[2] - pa[2] > 1:
            holes += [f"{pa[0]}.{pa[1]}.{n}"
                      for n in range(pa[2] + 1, pb[2])]
    missing = undocumented(holes, chlog)
    if missing:
        errors.append("numéro(s) de version SAUTÉ(S) sans explication : "
                      + ", ".join(missing)
                      + " — les nommer dans la section « ## Numéros de version sautés » du CHANGELOG")

    if verbose:
        print(f"  CMakeLists           {cmake_ver}")
        print(f"  CHANGELOG (courante) {chlog_cur}")
        print(f"  CHANGELOG (dernière) {top}")
        print(f"  releases             {', '.join(ordered)}")
        for name, versions in archived.items():
            print(f"  archive              docs/archive/{name} : {', '.join(versions) or 'aucune en-tête'}")
        if holes:
            print(f"  trous                {', '.join(holes)} (expliqués : {skipped_note})")

    print(f"\nVersion : {cmake_ver} — {len(releases)} release(s) au CHANGELOG"
          + (f", trou(s) documenté(s) : {', '.join(holes)}" if holes else ""))
    if errors:
        for e in errors:
            print(f"  ✗ {e}", file=sys.stderr)
        print("⚠ Rappel : NEOST_VERSION_STR est une variable de CACHE CMake. Après un "
              "bump, reconfigurer une fois avec -DNEOST_VERSION_STR=<version>, sinon "
              "`--version` ment.", file=sys.stderr)
        return 1
    print("VERSION OK (le binaire, lui, dépend du cache NEOST_VERSION_STR — cf. CLAUDE.md)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
