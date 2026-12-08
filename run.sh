#!/usr/bin/env bash
# run.sh — recompile au besoin puis lance NeoST.
#
# Recompile l'incrément (rapide si rien n'a changé), puis exécute la cible
# voulue avec les arguments passés tels quels.
#
# Usage :
#   ./run.sh                                   # GUI, ROM/disquette par défaut
#   ./run.sh roms/etos192fr.img disks/diskA.st # GUI, ROM + disquette explicites
#   ./run.sh --headless --frames 50 --screenshot s.ppm   # mode headless déterministe
#
# Variables d'env :
#   NEOST_BUILD=build   répertoire de build (défaut : build)
set -euo pipefail

# Racine du dépôt = répertoire de ce script.
cd "$(dirname "$0")"

BUILD_DIR="${NEOST_BUILD:-build}"

# Choix de la cible : --headless bascule sur neost-headless.
TARGET=neost
ARGS=()
for arg in "$@"; do
    if [ "$arg" = "--headless" ]; then
        TARGET=neost-headless
    else
        ARGS+=("$arg")
    fi
done

# Première fois ? Pas de build → setup complet (dépendances + sous-modules).
if [ ! -d "$BUILD_DIR" ]; then
    echo "==> Pas de build dans $BUILD_DIR — lancement de ./setup.sh…"
    NEOST_BUILD="$BUILD_DIR" ./setup.sh
fi

# Recompile l'incrément (no-op si à jour). Nombre de tâches = nombre de cœurs : « -j » sans
# valeur laisse make lancer toutes les compilations à la fois.
JOBS="$( (command -v nproc >/dev/null 2>&1 && nproc) || sysctl -n hw.ncpu 2>/dev/null || echo 2)"
# ${TARGET} entre accolades : sous le bash 3.2 de macOS en locale UTF-8, « $TARGET… » est lu
# comme une variable dont le nom finit par le premier octet de « … », non définie.
echo "==> Compilation de ${TARGET}…"
cmake --build "$BUILD_DIR" -j "$JOBS" --target "$TARGET"

echo "==> Lancement : $TARGET ${ARGS[*]:-}"
# Tableau vide : sous le bash 3.2 de macOS, « "${ARGS[@]}" » nu est une variable non
# définie pour « set -u », et « ./run.sh » sans argument s'arrêtait ici après la compilation.
exec "$BUILD_DIR/$TARGET" ${ARGS[@]+"${ARGS[@]}"}
