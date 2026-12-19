#!/bin/sh
# Régénère les ELF du banc DWARF (tests/debugger_tools_logic.cpp, testRealElf).
# Outils : m68k-elf-gcc 16.2.0 et binutils (Homebrew), vasmm68k_mot 1.9d.
# VASM=chemin/vers/vasmm68k_mot sh build.sh
set -e
cd "$(dirname "$0")"
GCC="m68k-elf-gcc -m68000 -O0 -ffreestanding -nostdlib -fno-ident -ffile-prefix-map=$PWD=. -Wa,--debug-prefix-map,$PWD=."
# Aucun chemin de la machine qui construit : -ffile-prefix-map et --debug-prefix-map.
# Exécutable lié à $30000 (point d'entrée vbl), table des lignes de gas (version 3) et DWARF 5 complet.
$GCC -g -gdwarf-3 -Wl,-Ttext=0x30000 -e vbl -Wl,-N -o gcc_dwarf3.elf main.c util.c
$GCC -g -gdwarf-5 -Wa,--gdwarf-5 -Wl,-Ttext=0x30000 -e vbl -Wl,-N -o gcc_dwarf5.elf main.c util.c
# Objet relogeable (gcc -c), une section par fonction : adresses et noms de fichier relogés.
# Extension .elf : .gitignore écarte les *.o.
$GCC -g -gdwarf-5 -Wa,--gdwarf-5 -ffunction-sections -c -o gcc_dwarf5_rel.elf util.c
# vasm : objet ELF relogeable, sections text et data. vasm inscrit son dossier courant
# (DW_AT_comp_dir) sans option pour le changer : assemblé dans un dossier neutre.
VASM=$(command -v "${VASM:-vasmm68k_mot}")
rm -rf /tmp/neost-elf && mkdir /tmp/neost-elf && cp demo.s /tmp/neost-elf/
(cd /tmp/neost-elf && "$VASM" -quiet -Felf -dwarf=3 -o vasm_dwarf3.elf demo.s)
cp /tmp/neost-elf/vasm_dwarf3.elf . && rm -rf /tmp/neost-elf
