#!/bin/sh
# Sortie de la démo et clavier, sur ST 1 Mo TOS 1.04 UK. Code 1 au premier écart.
#  1. Espace pendant la lecture d'une illustration : le timer C revient au TOS
#     (vecteur $114 en ROM, _hz_200 qui avance au bureau).
#  2. Souris rapide (déplacement de 57 = $39 par paquet) : la démo continue.
#  3. Espace pendant que la souris bouge : la démo rend la main.
# Usage : sh sortie.sh <racine NeoST> [disquette] (défaut : out/NeoST Megademo.st)
set -eu
neo=$(cd "$1" && pwd)
cd "$(dirname "$0")"
disk=${2:-out/NeoST Megademo.st}
rom="$neo/roms/tos104uk.img"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp "$disk" "$work/d.st"
run() { "$neo/build/neost-headless" "$rom" --machine st --mem 1m --disk "$work/d.st" --disk-ro "$@" 2>&1 | grep '^probe'; }
# Processus courant du TOS : variable dont l'adresse est à l'offset $28 de l'en-tête.
actpd=$(od -An -tx1 -j40 -N4 "$rom" | tr -d ' \n' | sed 's/^0*//')
# Première lecture : la trame où $114 quitte la ROM.
lit=$(run --frames 4000 --probe-every 1 --probe v=114:4 | awk '$4 ~ /^v=0x0000/ && $4 != "v=0x00000000" {sub("frame=","",$2); print $2; exit}')
[ -n "$lit" ] || { echo "FAIL: no picture read before frame 4000"; exit 1; }
F=$((lit + 100))
set -- $(run --scancode-at "$F" 39 --frames $((F + 1000)) --probe-every 200 --probe v=114:4 --probe hz=4ba:4 | tail -2 | awk '{print $4, $5}')
case "$3" in v=0x00F*) ;; *) echo "FAIL: Space during read $F leaves \$114 at $3"; exit 1;; esac
[ "$2" != "$4" ] || { echo "FAIL: Space during read $F, _hz_200 frozen ($4)"; exit 1; }
echo "ok: Space during the read at frame $F, timer C back ($3)"
# Souris : 300 allers-retours de 57 pixels, puis les mêmes de 8 avec Espace au milieu.
rl=$(awk 'BEGIN{for(i=0;i<150;i++) printf "RL"}')
p=$(run --mouse-step 57 --mouse-at $((lit - 600)) "$rl" --frames $((lit - 200)) --probe-every $((lit - 200)) --probe pd="$actpd":4 | tail -1 | awk '{print $4}')
q=$(run --frames $((lit - 200)) --probe-every $((lit - 200)) --probe pd="$actpd":4 | tail -1 | awk '{print $4}')
[ "$p" = "$q" ] || { echo "FAIL: fast mouse ends the demo ($p, expected $q)"; exit 1; }
echo "ok: fast mouse ignored"
r=$(run --mouse-at $((lit - 900)) "$rl$rl" --scancode-at $((lit - 600)) 39 --frames $((lit - 200)) --probe-every $((lit - 200)) --probe pd="$actpd":4 | tail -1 | awk '{print $4}')
[ "$r" != "$q" ] || { echo "FAIL: Space lost while the mouse moves"; exit 1; }
echo "ok: Space while the mouse moves"
