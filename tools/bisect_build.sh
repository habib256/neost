#!/usr/bin/env bash
# =============================================================================
#  bisect_build.sh — étape de `git bisect run` : construit la révision courante et
#  rend 125 (« à sauter ») si elle ne compile pas, puis lance le test donné.
#
#    git bisect start <mauvais> <bon>
#    git bisect run tools/bisect_build.sh python3 tools/run_falcon_ide.py
#
#  Sans commande de test, la construction seule fait le verdict (0 si elle réussit).
#  Pourquoi : quatre commits de la branche tt-falcon ne compilent pas seuls (ea0dadfb,
#  4b286799, 6a485e22, d2ab3a60, réparés par c9cc7154 ; DEV.md § Bisect). Un bisect qui
#  traverse la fusion 900bf840 les rencontre : sans ce 125, `git bisect run` les
#  classerait « mauvais » et désignerait un faux coupable.
#
#  Le test reçoit le dossier de construction dans NEOST_BUILD. Un code de test de 125 ou
#  plus (125 voudrait dire « sauter », plus de 127 arrête le bisect, un signal donne
#  128 + n) est ramené à 1 : un plantage du test est un verdict « mauvais », pas un saut.
#
#  Variables : NEOST_BISECT_BUILD (dossier, défaut build à la racine : c'est là que les bancs
#  tools/*.py cherchent leurs binaires),
#  NEOST_BISECT_TARGETS (défaut « neost-headless neost-selftest »), NEOST_BISECT_JOBS
#  (défaut 3), NEOST_BUILD_LOCK (fichier de verrou passé à lockf, s'il est posé).
# =============================================================================
set -u
ROOT="$(git rev-parse --show-toplevel)" || exit 125
BUILD="${NEOST_BISECT_BUILD:-$ROOT/build}"
TARGETS="${NEOST_BISECT_TARGETS:-neost-headless neost-selftest}"
JOBS="${NEOST_BISECT_JOBS:-3}"
REV="$(git rev-parse --short HEAD)"

lock=()
if [ -n "${NEOST_BUILD_LOCK:-}" ] && command -v lockf >/dev/null 2>&1; then
    lock=(lockf "$NEOST_BUILD_LOCK")
fi

if ! cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release >/dev/null; then
    echo "[bisect] $REV: configuration failed - skipped (125)" >&2
    exit 125
fi
for target in $TARGETS; do
    if ! ${lock[@]+"${lock[@]}"} cmake --build "$BUILD" -j"$JOBS" --target "$target" >/dev/null; then
        echo "[bisect] $REV: $target does not build - skipped (125)" >&2
        exit 125
    fi
done
echo "[bisect] $REV: built ($TARGETS)" >&2
[ $# -eq 0 ] && exit 0

NEOST_BUILD="$BUILD" "$@"
rc=$?
if [ "$rc" -ge 125 ]; then
    echo "[bisect] $REV: test exited $rc - counted as bad (1)" >&2
    exit 1
fi
exit "$rc"
