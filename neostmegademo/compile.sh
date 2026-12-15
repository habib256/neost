set -eu
m68k-elf-gcc -m68000 -mshort -mpcrel -O3 -fno-tree-loop-distribute-patterns -ffreestanding -fomit-frame-pointer -fwrapv -c cube.c -o out/cube.o
echo 'SECTIONS { . = 0; .text : { *(.entree) *(.text*) *(.rodata*) } }' >out/cube.ld
m68k-elf-ld -T out/cube.ld -o out/cube.elf out/cube.o "$(m68k-elf-gcc -m68000 -print-libgcc-file-name)"
m68k-elf-objcopy -j .text -O binary out/cube.elf out/cube.bin
m68k-elf-gcc -m68000 -mshort -mpcrel -O2 -ffreestanding -fomit-frame-pointer -fwrapv -c landscape.c -o out/land.o
m68k-elf-ld -T out/cube.ld -o out/land.elf out/land.o
m68k-elf-objcopy -j .text -O binary out/land.elf out/land.bin
python3 terrain.py
# Les boucles chaudes sont dans poly.s : compacter le reste, la mémoire est comptée.
m68k-elf-gcc -m68000 -mshort -mpcrel -Os -ffreestanding -fomit-frame-pointer -fwrapv -c spectacle.c -o out/show.o
# Places des champs de Faune, lues par poly.s.
m68k-elf-gcc -DDECALAGES -m68000 -mshort -mpcrel -Os -ffreestanding -fomit-frame-pointer -fwrapv -S spectacle.c -o out/decalages.txt
sed -n 's/^.*#PLACE \([A-Z]*\) \([0-9]*\).*$/    .equ \1,\2/p' out/decalages.txt >out/decalages.s
test "$(wc -l <out/decalages.s)" -eq 16
m68k-elf-as -m68000 poly.s -o out/poly.o
m68k-elf-ld --emit-relocs -T out/cube.ld -o out/show.elf out/show.o out/poly.o "$(m68k-elf-gcc -m68000 -print-libgcc-file-name)"
# Tout appel absolu serait invalide une fois ce bloc déplacé par le chargeur.
m68k-elf-objdump -r -j .text out/show.elf >out/show.reloc
if grep -E 'R_68K_(32|16|8)[[:space:]]' out/show.reloc; then
    echo "Absolute address in position-independent show code" >&2
    exit 1
fi
m68k-elf-objcopy -j .text -O binary out/show.elf out/show.bin
python3 caldera.py
m68k-elf-gcc -m68000 -mshort -mpcrel -O2 -ffreestanding -fomit-frame-pointer -fwrapv -c caldera.c -o out/caldera.o
m68k-elf-as -m68000 blocs.s -o out/blocs.o
m68k-elf-ld -T out/cube.ld -o out/caldera.elf out/caldera.o out/blocs.o
m68k-elf-objcopy -j .text -O binary out/caldera.elf out/caldera.bin
