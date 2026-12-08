#!/usr/bin/env bash
# Vérifie le flicker spec512 (Moira) : capture chaque trame d'une fenêtre où une
# image Spectrum 512 est affichée, et compte les pixels qui CHANGENT entre trames
# consécutives (= flicker, doit être 0 hors transitions d'image).
# Usage : spec512_flicker_check.sh [from] [to]
# Sortie : 0 sans flicker, 1 avec, 2 si la mesure n'a pas pu se faire (ROM ou disque
# absent, émulateur en échec, aucune capture). Avant le 2026-12-08, ces trois cas
# affichaient « paires avec flicker : 0 », comme une mesure réussie ; le comptage
# passait par ImageMagick, dont la version 7 n'était pas comprise (tools/ppm_flicker.py).
set -uo pipefail
# Racine du dépôt = parent du dossier tools/ (robuste au nom du dossier, ex. neost↔NEOST).
cd "$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ROM=roms/tos102uk.img
DISK=disks/etalons/spectrum_512_auto_diapo.st
FROM=${1:-500}; TO=${2:-1010}
case "$FROM$TO" in *[!0-9]*|"") echo "usage: $0 [from] [to] (frame numbers)" >&2; exit 2;; esac
for f in ./build/neost-headless "$ROM" "$DISK"; do
  [ -f "$f" ] || { echo "spec512_flicker_check : $f absent, mesure impossible" >&2; exit 2; }
done
TMP=$(mktemp -d) || exit 2
trap 'rm -rf "$TMP"' EXIT
END=$((TO+2))
if ! ./build/neost-headless "$ROM" --disk "$DISK" --fastfdc --cpu moira \
     --frames "$END" --shot-every 1 "$TMP/f_" >"$TMP/log" 2>&1; then
  echo "spec512_flicker_check : neost-headless en échec :" >&2
  tail -5 "$TMP/log" >&2
  exit 2
fi
python3 tools/ppm_flicker.py "$TMP" f_ "$FROM" "$TO"
