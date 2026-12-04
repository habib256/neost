#!/bin/sh
# =============================================================================
#  build.sh — construit le banc différentiel Crossbar NeoST ↔ Hatari crossbar.c.
#
#  Hors des paliers et hors de CMake. crossbar.c de Hatari (extern/hatari, gitignoré :
#  docs/HATARI_AUTOMATION.md) est recopié et compilé seul, ses en-têtes remplacés par
#  prelude.h ; aucune configuration de Hatari n'est nécessaire.
#
#  Usage : tools/crossbar_diff/build.sh && build/crossbar_diff/crossbar_diff --seeds 2000
#  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de développement, non livré.
# =============================================================================
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
HATARI=${HATARI:-$ROOT/extern/hatari}
OUT=${OUT:-$ROOT/build/crossbar_diff}
CC=${CC:-cc}
CXX=${CXX:-c++}
[ -f "$HATARI/src/falcon/crossbar.c" ] || { echo "HATARI=$HATARI : pas de src/falcon/crossbar.c"; exit 1; }
mkdir -p "$OUT/fakeinc"
cp "$HATARI/src/falcon/crossbar.c" "$HATARI/src/falcon/crossbar.h" "$OUT/"
for h in main audio configuration cycles cycInt dmaSnd m68000 ioMem log memorySnapShot mfp sound \
         microphone stMemory dsp clocks_timings video; do : > "$OUT/fakeinc/$h.h"; done
$CC -O2 -w -I"$OUT/fakeinc" -include "$HERE/prelude.h" -I"$OUT" -c "$HERE/hatari_side.c" -o "$OUT/hatari_side.o"
NINC="-I$ROOT/src"
for f in "$ROOT/src/core/Crossbar.cpp" "$ROOT/src/io/Dsp56001.cpp" "$ROOT/src/io/Dsp56001Ops.cpp" \
         "$ROOT/src/util/Log.cpp" "$HERE/crossbar_diff.cpp"; do
    $CXX -std=c++17 -O2 $NINC -c "$f" -o "$OUT/$(basename "$f" .cpp).o"
done
$CXX -o "$OUT/crossbar_diff" "$OUT"/crossbar_diff.o "$OUT"/Crossbar.o "$OUT"/Dsp56001.o \
    "$OUT"/Dsp56001Ops.o "$OUT"/Log.o "$OUT"/hatari_side.o
echo "$OUT/crossbar_diff"
