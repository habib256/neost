#!/usr/bin/env bash
# Copie dans $1 les données embarquées dans les paquets NeoST :
#   - EmuTOS (GPL) US/FR 192, 256 et 512 Ko (le 512 Ko sert le TT030 et le Falcon030)
#   - échantillons de lecteur + disks/diskA.st (générée par tools/make_floppy.py)
#   - les LICENCES (packaging/licenses/ + LICENSE) : obligatoire, cf. plus bas
# Les TOS propriétaires et les jeux sous copyright ne doivent JAMAIS entrer ici —
# liste explicite, pas de glob sur roms/ ni disks/.
#
# Le paquet est 100 % LIBRE PAR DÉFAUT (EmuTOS seul) depuis la purge du
# 2026-08-30 : les TOS Atari ne sont plus suivis par git, la CI ne les a plus.
# NeoST n'en a PAS besoin — il boote EmuTOS ; tos102uk/tos162uk ne servent
# qu'aux profils « 520 ST » et « 1040 STE ». NEOST_PACKAGE_NO_ATARI_TOS=0 les
# ré-embarque depuis des copies LOCALES (gitignorées, cf. tools/private_assets.sh)
# — décision de mainteneur, pour un paquet personnel, jamais pour une release.
set -euo pipefail
DEST="${1:?usage: stage_free_data.sh <dossier destination>}"
SRC="$(cd "$(dirname "$0")/.." && pwd)"
NO_ATARI="${NEOST_PACKAGE_NO_ATARI_TOS:-1}"

mkdir -p "$DEST/roms" "$DEST/disks"
# EmuTOS 512 Ko (2026-12-04) : sans lui, un paquet n'avait aucun TOS libre pour les profils
# TT030 et Falcon030 du GUI ; le choix automatique de la page Machine le prend pour eux.
FREE_ROMS=(etos192us.img etos192uk.img etos192fr.img etos256us.img etos256uk.img etos256fr.img etos512us.img etos512uk.img etos512fr.img)
ATARI_ROMS=(tos102uk.img tos162uk.img)
[ "$NO_ATARI" = "1" ] && ATARI_ROMS=()
for rom in "${FREE_ROMS[@]}" ${ATARI_ROMS[@]+"${ATARI_ROMS[@]}"}; do
    cp "$SRC/roms/$rom" "$DEST/roms/"
done
cp -r "$SRC/roms/drivesound" "$DEST/roms/"
# Banque General MIDI (TimGM6mb, GPL-2 — cf. roms/gm/README.md et packaging/licenses).
# SANS ELLE, la case « Built-in General MIDI synth » est MORTE dans tous les paquets
# livrés : le synthé intégré des plateformes sans DLSMusicDevice est TinySoundFont,
# qui ne joue rien sans banque, et aucun système Windows ne fournit de .sf2. Le
# dossier est petit (6 Mo) au regard de ce qu'il débloque.
mkdir -p "$DEST/roms/gm"
cp "$SRC/roms/gm/TimGM6mb.sf2" "$SRC/roms/gm/README.md" "$DEST/roms/gm/"
cp "$SRC/disks/diskA.st" "$DEST/disks/"

# Démos de démonstration — les trois productions demoscene que la purge du
# 2026-08-30 a délibérément GARDÉES (diffusion libre par usage de la scène,
# cf. docs/archive/CHANGELOG_0.6.md, entrée du 2026-08-30). Elles ne sont pas décoratives : ce sont les étalons qui
# exercent le plus le Shifter (4 bordures, overscan med-res, rasters fins), et
# elles donnent au paquet de quoi se montrer sans aucune image sous copyright.
# ⚠ Liste EXPLICITE, jamais un glob sur disks/etalons/ : ce dossier contient
# aussi des images de test générées et des disques de travail.
DEMO_DISKS=(cuddly_demos.msa nocooper.msa closure.msa)
for d in "${DEMO_DISKS[@]}"; do
    cp "$SRC/disks/etalons/$d" "$DEST/disks/"
done
# NeoST Megademo (2026-12-16) : la démo du projet, création originale, sources dans le dépôt
# neostgames. Livrée sous le nom que lui donne déjà la page web (CMakeLists.txt,
# NEOST_WEB_CATALOG_DEMOS) : le nom source porte des espaces. Recopier la disquette après
# chaque version de la démo.
MEGADEMO="neost_megademo.st"
cp "$SRC/disks/etalons/demos/NeoST Megademo - NeoST (ST 1MB).st" "$DEST/disks/$MEGADEMO"
# Cubase Lite (Steinberg, freeware — déclaration du Steinberg Service Team du
# 26.04.1999, CD Keyboards). Disquette 720 Ko : CB_LITE.PRG à la racine, MROS à
# côté, DESKTOP.INF #Z qui le lance sous TOS 1.04. Pas couvert par la GPL.
cp "$SRC/disks/cubase_lite.st" "$DEST/disks/"
# Réseau intégré : STinG 1.26 (freeware) + pilote EtherNEC ENEC.STX (GPL-2), boot en
# AUTO — cf. THIRD-PARTY.txt. Sans ce disque, la carte NetUSBee/EtherNEC et le NAT
# intégré n'ont aucun logiciel côté ST dans le paquet. Décision de mainteneur, 2026-11-11.
cp "$SRC/disks/sting_ethernec.st" "$DEST/disks/"
# Catalogue des disquettes de compilation (MIT, © Dimitris Filios) : nomme les menus de
# la scène dans la ludothèque et la borne (resolveData cherche exeDir/../data). Sa licence
# l'accompagne, comme l'exige la MIT.
mkdir -p "$DEST/data/compdisks"
cp "$SRC/data/compdisks/CompDisks.json" "$SRC/data/compdisks/SuperGAU.json" \
   "$SRC/data/compdisks/AtariPD.json" "$SRC/data/compdisks/SidecarTridge.json" \
   "$SRC/data/compdisks/FaSTClub.json" "$SRC/data/compdisks/Floppyshop.json" \
   "$SRC/data/compdisks/STFormat.json" "$SRC/data/compdisks/Fingerprints.tsv" \
   "$SRC/data/compdisks/LICENSE" "$SRC/data/compdisks/README.md" "$DEST/data/compdisks/"

# Disque de départ de NeoST Workstation (Ocean et Graphite, ~3,7 Mo) : le menu des modèles
# l'installe dans le dossier de données de l'utilisateur, sans terminal. Fabriqué par
# tools/build_workstation_starter.py dans build/workstation (job workstation-disk de la CI) ;
# libre (FreeMiNT, XaAES, TeraDesk, fVDI), sources publiées avec la version. Absent d'un
# build local, il manque au paquet : le menu propose alors « Open existing... ».
STARTER="${NEOST_WORKSTATION_STARTER:-$SRC/build/workstation}"
if [ -s "$STARTER/starter.lzma" ] && [ -s "$STARTER/starter.ini" ]; then
    mkdir -p "$DEST/workstation"
    cp "$STARTER/starter.lzma" "$STARTER/starter.ini" "$SRC/packaging/workstation/SOURCES.txt" "$DEST/workstation/"
    STARTER_TXT=" + disque Workstation"
elif [ "${NEOST_REQUIRE_WORKSTATION:-0}" = "1" ]; then
    echo "ERREUR : disque de départ Workstation absent de $STARTER" >&2
    exit 1
else
    echo "NOTE : pas de disque de départ Workstation dans $STARTER (python3 tools/build_workstation_starter.py)" >&2
    STARTER_TXT=""
fi

# Polices de l'interface (resolveData cherche exeDir/../fonts) : DejaVu Sans et
# Font Awesome Free, toutes deux librement redistribuables. SANS elles, le GUI
# se replie EN SILENCE sur la police bitmap d'ImGui et TOUS les pictogrammes
# deviennent des carrés vides — dont deux boutons purement iconiques (retrait de
# breakpoint/watchpoint) qui n'ont alors plus aucun libellé. Invisible en CI
# (le smoke est headless), très visible chez l'utilisateur.
cp -r "$SRC/fonts" "$DEST/"

# LICENCES — obligatoire, pas décoratif. Le paquet embarque du GPLv3 (NeoST) et du
# GPLv2 (EmuTOS) : la GPL exige que le texte de licence ACCOMPAGNE le binaire, et
# qu'une offre de source figure quelque part. Jusqu'au 2026-08-19 les paquets
# publiés ne contenaient AUCUN de ces fichiers — non-conformité pure, invisible en
# CI parce qu'aucun test ne regardait le contenu du paquet.
mkdir -p "$DEST/licenses"
cp "$SRC/LICENSE" "$DEST/licenses/GPL-3.0.txt"
cp "$SRC/packaging/licenses/GPL-2.0.txt" "$DEST/licenses/"
cp "$SRC/packaging/licenses/THIRD-PARTY.txt" "$DEST/licenses/"

# Garde-fou : seules EmuTOS + tos102uk/tos162uk (profils ST/STE) sont autorisées.
# (pas de -printf : find BSD de macOS ne le connaît pas)
STRAY=$(find "$DEST/roms" -maxdepth 1 -name '*.img' \
        ! -name 'etos*' ! -name 'tos102uk.img' ! -name 'tos162uk.img')
if [ -n "$STRAY" ]; then
    echo "ERREUR : ROM non autorisée dans le paquet : $STRAY" >&2
    exit 1
fi
# Garde-fou symétrique : en mode libre, AUCUNE ROM Atari ne doit subsister (un
# répertoire de destination réutilisé d'un build précédent en garderait une).
if [ "$NO_ATARI" = "1" ]; then
    ATARI_STRAY=$(find "$DEST/roms" -maxdepth 1 -name 'tos*.img')
    if [ -n "$ATARI_STRAY" ]; then
        echo "ERREUR : NEOST_PACKAGE_NO_ATARI_TOS=1 mais ROM Atari présente : $ATARI_STRAY" >&2
        exit 1
    fi
fi
# Garde-fou licences : le paquet ne part pas sans elles.
for lic in GPL-3.0.txt GPL-2.0.txt THIRD-PARTY.txt; do
    [ -s "$DEST/licenses/$lic" ] || { echo "ERREUR : licence manquante : $lic" >&2; exit 1; }
done
DEMOS_TXT="$MEGADEMO ${DEMO_DISKS[*]}"
if [ "$NO_ATARI" = "1" ]; then
    echo "OK : données paquet copiées dans $DEST (EmuTOS SEUL + drivesound + banque GM + diskA.st + démos [$DEMOS_TXT] + cubase_lite.st + sting_ethernec.st + licences$STARTER_TXT)"
else
    echo "OK : données paquet copiées dans $DEST (EmuTOS + tos102uk + tos162uk + drivesound + banque GM + diskA.st + démos [$DEMOS_TXT] + cubase_lite.st + sting_ethernec.st + licences$STARTER_TXT)"
fi
