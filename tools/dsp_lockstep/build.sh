#!/bin/sh
# =============================================================================
#  build.sh — construit le banc différentiel DSP56001 NeoST ↔ Hatari.
#
#  Hors des paliers et hors de CMake : il compile dsp_cpu.c et dsp_core.c de Hatari
#  (extern/hatari, gitignoré, à cloner et configurer : docs/HATARI_AUTOMATION.md).
#  dsp_cpu.c passe d'abord par patch_hatari.py (trois fonctions au calcul du manuel,
#  avec compteurs) ; dsp_core.c est compilé tel quel.
#
#  Usage : tools/dsp_lockstep/build.sh        → build/dsp_lockstep/dsp_lockstep
#          HATARI=/autre/hatari CXX=g++ tools/dsp_lockstep/build.sh
#  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de développement, non livré.
# =============================================================================
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
HATARI=${HATARI:-$ROOT/extern/hatari}
OUT=${OUT:-$ROOT/build/dsp_lockstep}
CC=${CC:-cc}
CXX=${CXX:-c++}
[ -f "$HATARI/src/falcon/dsp_cpu.c" ] || { echo "HATARI=$HATARI : pas de src/falcon/dsp_cpu.c"; exit 1; }
[ -f "$HATARI/build/config.h" ] || { echo "HATARI=$HATARI : build/config.h absent (configurer Hatari)"; exit 1; }
mkdir -p "$OUT"

python3 "$HERE/patch_hatari.py" "$HATARI/src/falcon/dsp_cpu.c" "$OUT/dsp_cpu_um.c"

# Noms des gestionnaires de Hatari (opcodes8h[], opcodes_alu[]) pour les statistiques.
python3 - "$HATARI/src/falcon/dsp_cpu.c" "$OUT/opnames.inc" <<'EOF'
import re, sys
src = open(sys.argv[1]).read()
def names(table):
    body = re.search(r'static const dsp_emul_t %s\[\d+\] = \{(.*?)\};' % table, src, re.S).group(1)
    body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
    return [n for n in re.findall(r'[A-Za-z0-9_]+', body)]
out = []
for t, n in (('opcodes8h', 512), ('opcodes_alu', 256)):
    v = names(t)
    assert len(v) == n, (t, len(v))
    out.append('static const char* const hatari_%s[%d] = {\n%s\n};\n' % (t, n, ',\n'.join('"%s"' % x for x in v)))
open(sys.argv[2], 'w').write('\n'.join(out))
EOF

HINC="-I$HATARI/build -I$HATARI/src/includes -I$HATARI/src/debug -I$HATARI/src/falcon -I$HATARI/src -I$HATARI/src/cpu"
$CC -O2 -w $HINC -c "$OUT/dsp_cpu_um.c" -o "$OUT/hatari_dsp_cpu.o"
$CC -O2 -w $HINC -c "$HATARI/src/falcon/dsp_core.c" -o "$OUT/hatari_dsp_core.o"
$CC -O2 -c "$HERE/hatari_stubs.c" -o "$OUT/hatari_stubs.o"

NINC="-I$ROOT/src -I$HERE -I$OUT"
for f in "$ROOT/src/io/Dsp56001.cpp" "$ROOT/src/io/Dsp56001Ops.cpp" "$ROOT/src/io/Dsp56001Sci.cpp" "$ROOT/src/util/Log.cpp" "$ROOT/src/util/Env.cpp" \
         "$HERE/dsp_lockstep_neost.cpp"; do
    $CXX -std=c++17 -O2 $NINC -c "$f" -o "$OUT/$(basename "$f" .cpp).o"
done
$CXX -std=c++17 -O2 $NINC -I"$HATARI/src/falcon" -c "$HERE/dsp_lockstep.cpp" -o "$OUT/dsp_lockstep.o"
$CXX -o "$OUT/dsp_lockstep" "$OUT"/dsp_lockstep.o "$OUT"/dsp_lockstep_neost.o "$OUT"/Dsp56001.o \
    "$OUT"/Dsp56001Ops.o "$OUT"/Dsp56001Sci.o "$OUT"/Log.o "$OUT"/Env.o "$OUT"/hatari_dsp_cpu.o "$OUT"/hatari_dsp_core.o "$OUT"/hatari_stubs.o
echo "$OUT/dsp_lockstep"
