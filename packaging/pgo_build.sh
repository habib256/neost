#!/usr/bin/env bash
# =============================================================================
#  pgo_build.sh — build guidé par profil (PGO) + LTO, en deux passes, pour les
#  paquets de bureau (macOS, AppImage, Windows). Le Pi garde ses scripts
#  (packaging/raspberry/), qui font la même chose avec -mcpu.
#
#    packaging/pgo_build.sh BUILD_DIR [arguments cmake…]
#
#  1. configure + compile neost-headless INSTRUMENTÉ (-fprofile-generate) ;
#  2. parcours d'entraînement packaging/raspberry/pgo_train.sh (charges publiques :
#     ST, STE, TT, Falcon, DSP, son) ;
#  3. contrôle : un profil doit exister pour Cpu68k, Bus, Shifter, Moira et
#     Dsp56001, sinon ÉCHEC (un PGO sans profil sort sans gain et sans message) ;
#  4. reconfigure DANS LE MÊME DOSSIER avec -fprofile-use + LTO, compile tout.
#
#  Gain mesuré (docs/PERFORMANCE.md § 5, « PGO et LTO des paquets de bureau »,
#  clang d'Apple, M1) : −22 à −28 % de cycles sur ST, STE, TT et Falcon, état
#  identique à l'octet.
#
#  Environnement :
#    PGO_LDFLAGS   drapeaux d'édition de liens du paquet (-static…) : ne PAS les
#                  passer en -DCMAKE_EXE_LINKER_FLAGS, ce script les complète ;
#    PGO_JOBS      parallélisme (défaut : nombre de cœurs) ;
#    NEOST_PGO=0   build simple en une passe (-O3, sans profil ni LTO).
#
#  ⚠ Les deux passes partagent BUILD_DIR, jamais deux dossiers : GCC relit chaque
#  .gcda à côté de son objet (docs/PERFORMANCE.md § 5, le piège du PGO).
# =============================================================================
set -euo pipefail

BUILD_DIR="${1:?usage: pgo_build.sh BUILD_DIR [arguments cmake…]}"
shift
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
JOBS="${PGO_JOBS:-$( (nproc || sysctl -n hw.ncpu) 2>/dev/null || echo 2)}"
LDF="${PGO_LDFLAGS:-}"

if [ "${NEOST_PGO:-1}" = "0" ]; then
    echo "[pgo_build] NEOST_PGO=0 : build simple, sans profil ni LTO"
    cmake -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release "$@" -DCMAKE_EXE_LINKER_FLAGS="$LDF"
    cmake --build "$BUILD_DIR" -j"$JOBS"
    exit 0
fi

# Compilateur d'abord (configuration sans drapeaux) : les deux familles ne rangent pas
# leurs profils de la même façon.
cmake -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release "$@" >/dev/null
COMPILER_ID=$(sed -n 's/^set(CMAKE_CXX_COMPILER_ID "\(.*\)")$/\1/p' \
              "$BUILD_DIR"/CMakeFiles/*/CMakeCXXCompiler.cmake | head -n 1)
echo "[pgo_build] compilateur : ${COMPILER_ID:-inconnu}"

PROFDIR="$ROOT/$BUILD_DIR-profile"     # clang : fichiers .profraw / .profdata
rm -rf "$PROFDIR"
mkdir -p "$PROFDIR"
case "$COMPILER_ID" in
    # GCC : sans dossier, chaque .gcda s'écrit à côté de son objet, et la seconde passe
    # l'y relit. Aucun chemin absolu à recoder (lettre de lecteur sous Windows), aucun
    # chemin POSIX de MSYS2 donné à un compilateur natif. Anciens profils effacés.
    GNU)     GEN="-fprofile-generate"
             find "$BUILD_DIR" -name '*.gcda' -delete ;;
    *Clang*) GEN="-fprofile-generate=$PROFDIR" ;;
    *)       echo "ERREUR : compilateur « ${COMPILER_ID:-?} » non pris en charge par pgo_build.sh"
             exit 1 ;;
esac

echo "[pgo_build] passe 1/2 — neost-headless instrumenté"
cmake -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release "$@" \
      -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=OFF \
      -DCMAKE_C_FLAGS="$GEN" -DCMAKE_CXX_FLAGS="$GEN" \
      -DCMAKE_EXE_LINKER_FLAGS="$LDF $GEN"
cmake --build "$BUILD_DIR" -j"$JOBS" --target neost-headless

HEADLESS="$BUILD_DIR/neost-headless"
[ -f "$HEADLESS.exe" ] && HEADLESS="$HEADLESS.exe"

echo "[pgo_build] parcours d'entraînement"
packaging/raspberry/pgo_train.sh "$HEADLESS" "$ROOT"

# macOS universel : la tranche x86_64 a ses propres compteurs. Sous Rosetta, quand il
# est là, elle s'entraîne aussi ; sinon elle reprend le profil de la tranche arm64
# (mêmes sources, fonctions appariées par nom et empreinte, écarts ignorés).
if [ "$(uname -s)" = Darwin ] && lipo -info "$HEADLESS" 2>/dev/null | grep -qw x86_64 \
   && [ "$(uname -m)" = arm64 ]; then
    if arch -x86_64 "$HEADLESS" --version >/dev/null 2>&1; then
        echo "[pgo_build] tranche x86_64 : entraînement sous Rosetta"
        WRAP="$PROFDIR/headless-x86_64.sh"
        printf '#!/bin/sh\nexec arch -x86_64 "%s" "$@"\n' "$ROOT/$HEADLESS" > "$WRAP"
        chmod +x "$WRAP"
        packaging/raspberry/pgo_train.sh "$WRAP" "$ROOT"
    else
        echo "[pgo_build] Rosetta absent : la tranche x86_64 reprend le profil arm64"
    fi
fi

MUST="Cpu68k Bus Shifter Moira Dsp56001"
case "$COMPILER_ID" in
    *Clang*)
        PROFDATA="$PROFDIR/neost.profdata"
        LLVM_PROFDATA=$(command -v llvm-profdata || xcrun --find llvm-profdata)
        "$LLVM_PROFDATA" merge -o "$PROFDATA" "$PROFDIR"/*.profraw
        FUNCS=$("$LLVM_PROFDATA" show --all-functions "$PROFDATA")
        for must in $MUST; do
            grep -q "$must" <<< "$FUNCS" \
                || { echo "ERREUR : aucun profil pour $must — entraînement muet, build refusé"; exit 1; }
        done
        USE="-fprofile-use=$PROFDATA -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date"
        ;;
    GNU)
        echo "[pgo_build] profils collectés : $(find "$BUILD_DIR" -name '*.gcda' | wc -l)"
        for must in $MUST; do
            find "$BUILD_DIR" -name "*${must}*.gcda" | grep -q . \
                || { echo "ERREUR : aucun profil pour $must — entraînement muet, build refusé"; exit 1; }
        done
        # -fprofile-partial-training : le frontend GUI, jamais entraîné, reste optimisé
        # normalement au lieu d'être traité comme froid. -fprofile-correction : compteurs
        # d'un programme à plusieurs fils légèrement incohérents, réparés.
        USE="-fprofile-use -fprofile-correction -fprofile-partial-training -Wno-missing-profile"
        ;;
esac

echo "[pgo_build] passe 2/2 — build final (profil + LTO)"
cmake -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release "$@" \
      -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=ON \
      -DCMAKE_C_FLAGS="$USE" -DCMAKE_CXX_FLAGS="$USE" \
      -DCMAKE_EXE_LINKER_FLAGS="$LDF"
cmake --build "$BUILD_DIR" -j"$JOBS"
echo "[pgo_build] terminé : $BUILD_DIR (PGO + LTO)"
