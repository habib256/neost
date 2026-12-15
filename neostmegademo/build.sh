#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p out export
if [ -z "${VASM:-}" ] && [ -x .local/vasmm68k_mot ]; then
    export VASM="$PWD/.local/vasmm68k_mot"
fi
sh compile.sh
python3 flight_music.py
python3 showgen.py
python3 faune3d.py
python3 apercu.py --controle
python3 forge.py
python3 route.py
python3 riviera.py
python3 gallery.py
sh show.sh
