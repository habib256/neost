#!/usr/bin/env bash
# =============================================================================
#  beamsync_diff.sh — diff cycle-exact NeoST ↔ oracle Hatari de la PHASE
#  CPU↔faisceau : où (cycle/ligne du faisceau) chaque IRQ/exception est prise,
#  et où le CPU échantillonne le compteur vidéo $FF8205/07/09.
#
#  Usage : beamsync_diff.sh <tos> <disk|-> <vbls> [machine]
#  Ex.   : tools/beamsync_diff.sh roms/tos102uk.img - 250 st
#          tools/beamsync_diff.sh roms/tos102fr.img "disks/st/Enchanted Land (1990)(Thalion).st" 1200 st
#
#  Produit bs_neo.txt (NeoST) et bs_hat.txt (Hatari) dans un dossier NEUF, affiché en
#  fin de course (ou dans $BEAMSYNC_OUT), + un résumé des exceptions/IRQ et de leur
#  cycle. Sert de garde-fou au chantier beam-sync : l'objectif est que les cycles
#  d'entrée d'IRQ (et leur jitter trame-à-trame) CONVERGENT vers l'oracle.
#
#  Avant le 2026-12-08 les traces allaient dans /tmp/bs_*.txt, à nom fixe : quand NeoST
#  ou Hatari échouait, le résumé montrait les traces de la course PRÉCÉDENTE comme si
#  elles venaient de celle-ci. Un échec de NeoST arrête maintenant le script, et un
#  Hatari absent ou en échec est dit. Les chemins absolus sont acceptés.
#  (c) 2026 VERHILLE Arnaud — projet NeoST.
# =============================================================================
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HEADLESS="$ROOT/build/neost-headless"
HATARI="${HATARI:-/opt/homebrew/bin/hatari}"

TOS=${1:?tos}; DISK=${2:-"-"}; VBLS=${3:-250}; MACHINE=${4:-st}
case "$VBLS" in *[!0-9]*|"") echo "beamsync_diff : <vbls> doit être un nombre de trames" >&2; exit 2;; esac
# Chemin relatif = relatif au dépôt ; un chemin absolu reste tel quel.
in_repo() { case "$1" in /*) printf '%s' "$1";; *) printf '%s' "$ROOT/$1";; esac; }
TOS=$(in_repo "$TOS")
[ "$DISK" != "-" ] && DISK=$(in_repo "$DISK")
for f in "$HEADLESS" "$TOS"; do
  [ -f "$f" ] || { echo "beamsync_diff : $f absent" >&2; exit 2; }
done
[ "$DISK" = "-" ] || [ -f "$DISK" ] || { echo "beamsync_diff : $DISK absent" >&2; exit 2; }

if [ -n "${BEAMSYNC_OUT:-}" ]; then
  OUT=$BEAMSYNC_OUT
  mkdir -p "$OUT" || exit 2
  rm -f "$OUT"/bs_neo.txt "$OUT"/bs_hat.txt "$OUT"/bs_neo.log "$OUT"/bs_hat.log
else
  OUT=$(mktemp -d "${TMPDIR:-/tmp}/beamsync.XXXXXX") || exit 2
fi
NEO=$OUT/bs_neo.txt; HAT=$OUT/bs_hat.txt

# ---- NeoST : trace instructions + IRQ + lectures compteur vidéo --------------
neo_args=("$TOS" --machine "$MACHINE" --mem 512k --frames "$VBLS"
          --trace "$NEO" --regs --irq --fastfdc)
[ "$DISK" != "-" ] && neo_args+=(--disk "$DISK")
echo "[neost] $HEADLESS ${neo_args[*]}"
if ! NEOST_VC_TRACE=1 NEOST_SYNC_TRACE=1 "$HEADLESS" "${neo_args[@]}" >"$OUT/bs_neo.log" 2>&1; then
  echo "beamsync_diff : neost-headless en échec (journal : $OUT/bs_neo.log)" >&2
  tail -5 "$OUT/bs_neo.log" >&2
  exit 1
fi

# ---- Hatari : exceptions + VBL/HBL + cycles vidéo ----------------------------
hatari_ok=0
if [ -x "$HATARI" ] || command -v "$HATARI" >/dev/null 2>&1; then
  mkdir -p "$OUT/hatari_home"
  hat_args=(--machine "$MACHINE" --tos "$TOS"
            --sound off --fast-forward on --confirm-quit off --statusbar off
            --frameskips 0 --alert-level fatal
            --trace cpu_exception,video_vbl,video_hbl,video_addr
            --trace-file "$HAT" --run-vbls "$VBLS")
  [ "$DISK" != "-" ] && hat_args+=(--disk-a "$DISK")
  echo "[hatari] $HATARI ${hat_args[*]}"
  # Hatari rend souvent un code non nul en fin de --run-vbls : seule la trace fait foi.
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy HOME="$OUT/hatari_home" \
    "$HATARI" "${hat_args[@]}" >"$OUT/bs_hat.log" 2>&1 || true
  [ -s "$HAT" ] && hatari_ok=1
fi

# ---- Résumé ------------------------------------------------------------------
echo "=============================================================="
echo "NeoST IRQ pris (échantillon) :"; grep -iE 'irq|interrupt|exception|level' "$NEO" 2>/dev/null | head -8
echo "--------------------------------------------------------------"
if [ "$hatari_ok" = 1 ]; then
  echo "Hatari exceptions (échantillon) :"; grep -iE 'exception|autovector|interrupt' "$HAT" 2>/dev/null | head -8
  echo "--------------------------------------------------------------"
  echo "Hatari video_vbl (cycle d'entrée VBL par trame) :"; grep -iE 'vbl' "$HAT" 2>/dev/null | head -8
else
  echo "Hatari : AUCUNE trace ($HATARI absent ou en échec, journal : $OUT/bs_hat.log)"
fi
echo "=============================================================="
echo "traces complètes : $NEO  /  $HAT  (journaux : $OUT/bs_*.log)"
[ "$hatari_ok" = 1 ] || exit 1
