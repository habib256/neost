#!/usr/bin/env bash
# =============================================================================
#  build_libretro_pgo.sh — Cœur libretro compilé avec profil (PGO) et LTO, clang.
#
#  Trois temps dans UN dossier de build : compteurs (-fprofile-instr-generate),
#  entraînement sur le banc fonctionnel (tools/run_libretro.py : disquettes, programmes,
#  états, anticipation, clavier virtuel…), le banc de performances (tools/libretro_bench.py,
#  ST et STE) et des démos ST, STE, TT et Falcon (tools/libretro_pgo_train.py), puis recompilation avec le profil et
#  -flto=thin. Le profil ne change que la disposition du code : états identiques à
#  l'octet au module -O3 nu (vérifié le 2026-12-03).
#
#  Mesuré le 2026-12-03, Apple M1, à code identique, médianes d'un retro_run :
#  bureau 1,14-1,18 → 0,95-0,99 ms ; programme actif 2,20 → 1,86 ms (−14 à −16 %).
#  LTO seul : −2 à −5 %.
#
#  Usage : tools/build_libretro_pgo.sh [dossier [options CMake…]]
#          (défaut : build-libretro-pgo ; les options vont aux deux configurations,
#          p. ex. -DNEOST_VERSION_STR=… ou "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64" :
#          l'entraînement joue la tranche de l'hôte, le profil sert aux deux.)
#  C'est le module des paquets macOS (release.yml, job libretro) ; Linux (GCC) et
#  Windows (MinGW) restent en -O3.
#  Le module sort dans <dossier>/neost_libretro.<ext>. clang seulement (llvm-profdata,
#  `xcrun` sous macOS) ; GCC demanderait -fprofile-generate/-use et ses .gcda.
#
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
BUILD="$(cd "$ROOT" && mkdir -p "${1:-build-libretro-pgo}" && cd "${1:-build-libretro-pgo}" && pwd)"
EXTRA=("${@:2}")
PROF="$BUILD/pgo-profiles"
JOBS="${NEOST_JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}"

if command -v xcrun >/dev/null 2>&1; then PROFDATA=(xcrun llvm-profdata)
elif command -v llvm-profdata >/dev/null 2>&1; then PROFDATA=(llvm-profdata)
else echo "llvm-profdata not found (clang toolchain required)" >&2; exit 1; fi
if ! "${CXX:-c++}" --version 2>/dev/null | grep -qi clang; then
    echo "clang required (CXX=${CXX:-c++} is not clang)" >&2; exit 1
fi

configure() {   # $1 = drapeaux de compilation et d'édition de liens
    cmake -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DNEOST_LIBRETRO_ONLY=ON \
          -DCMAKE_C_FLAGS="$1" -DCMAKE_CXX_FLAGS="$1" -DCMAKE_SHARED_LINKER_FLAGS="$1" \
          ${EXTRA[@]+"${EXTRA[@]}"} >/dev/null
    cmake --build "$BUILD" -j "$JOBS" --target neost_libretro
}
module() { ls "$BUILD"/neost_libretro.{dylib,so,dll} 2>/dev/null | head -1; }

echo "== 1/3 instrumented build"
configure "-fprofile-instr-generate"
rm -rf "${PROF:?}" && mkdir -p "$PROF"

echo "== 2/3 training"
export LLVM_PROFILE_FILE="$PROF/neost-%p.profraw"
python3 tools/run_libretro.py --module "$(module)"
python3 tools/libretro_bench.py --module "$(module)" --passes 1 --machines st,ste --frames 300 --iters 20 >/dev/null
python3 tools/libretro_pgo_train.py --module "$(module)" --jobs "$((JOBS > 3 ? 3 : JOBS))"
unset LLVM_PROFILE_FILE
"${PROFDATA[@]}" merge -o "$BUILD/neost.profdata" "$PROF"/*.profraw
rm -rf "${PROF:?}"
# Un profil vide passerait sans rien dire : le module sortirait sans gain.
# (Compté sans grep -q : sous pipefail, sa sortie anticipée ferait échouer le tube.)
FUNCS="$("${PROFDATA[@]}" show --all-functions "$BUILD/neost.profdata")"
for must in Moira Cpu68k Shifter Videl Dsp56001 Crossbar; do
    if [ "$(grep -c "$must" <<< "$FUNCS")" = 0 ]; then
        echo "profile has no $must functions: training did not reach them" >&2; exit 1
    fi
done

echo "== 3/3 profile-guided build"
configure "-flto=thin -fprofile-instr-use=$BUILD/neost.profdata -Wno-profile-instr-unprofiled"
echo "module: $(module)"
