#!/bin/sh
# Monter une copie par machine. Le test couvre le générique et le retour au logo.
set -eu
neo=$(cd "$1" && pwd)
cd "$(dirname "$0")"
work=$(mktemp -d)
echo "Test captures in $work"
for model in st ste; do
    rom=104
    if [ "$model" = ste ]; then rom=162; fi
    mkdir "$work/$model"
    cp "out/NeoST Megademo.st" "$work/$model/d.st"
    "$neo/build/neost-headless" "$neo/roms/tos${rom}uk.img" --machine "$model" --mem 1m \
        --disk "$work/$model/d.st" --disk-ro --frames 38508 --shot-every 37 "$work/$model/f" \
        --sound-dump "$work/$model/sound.wav" --scancode-at 38158 39
    # Le cube souvenir montre chaque face quelques trames seulement : captures serrées.
    mkdir "$work/$model/cube"
    "$neo/build/neost-headless" "$neo/roms/tos${rom}uk.img" --machine "$model" --mem 1m \
        --disk "$work/$model/d.st" --disk-ro --frames 28400 --save-state "$work/$model/cube.state"
    "$neo/build/neost-headless" "$neo/roms/tos${rom}uk.img" --machine "$model" --mem 1m \
        --disk "$work/$model/d.st" --disk-ro --load-state "$work/$model/cube.state" \
        --frames 2450 --shot-every 7 "$work/$model/cube/f"
done
python3 check.py "$work/st" "$work/ste"
# Sortie par Espace et clavier (souris rapide, Espace pendant une lecture).
sh sortie.sh "$neo"
