#!/bin/sh
set -eu
cd "$(dirname "$0")"
m68k-elf-gcc -DSHOW -m68000 -mshort -mpcrel -O2 -ffreestanding -fomit-frame-pointer -fwrapv -c landscape.c -o out/decor.o
m68k-elf-ld -T out/cube.ld -o out/decor.elf out/decor.o
m68k-elf-objcopy -j .text -O binary out/decor.elf out/decor.bin
"${VASM:-vasmm68k_mot}" -DSHOW=1 -DCLASSIC=1 ${OPTIONS:-} -m68000 -Ftos -noesc -no-opt -o out/MEGADEMO.PRG Direct.s
python3 pack.py out/MEGADEMO.PRG
disk="out/NeoST Megademo.st"
dd if=/dev/zero of="$disk" bs=1024 count=720 2>/dev/null
mformat -i "$disk" -a -t 80 -h 2 -s 9 -v MEGADEMO ::
mmd -i "$disk" ::AUTO
mcopy -i "$disk" out/MEGADEMO.PRG ::AUTO/MEGADEMO.PRG
# Le fichier inclut une marge avant la première piste illustrée.
python3 - <<'END'
from pathlib import Path
size=Path("out/MEGADEMO.PRG").stat().st_size
start=14+2+2*((size+1023)//1024)
assert start<=33*18
cube=Path('out/faces.lz').read_bytes()
assert len(cube)<=64512
with open("out/GALERIE.DAT","wb") as f:
    f.write(bytes((33*18-start)*512))
    cube=cube.ljust(64512,b"\0")
    for pos,k in enumerate(('ART1','vol','auto','ART3','ART4','ART5','cosmos','ART6','ART7')):
        if pos<7:f.write(cube[pos*9216:(pos+1)*9216])
        pic=Path(f"out/{k}.PIC").read_bytes()
        assert len(pic)==36864
        f.write(pic)
END
mcopy -i "$disk" out/GALERIE.DAT ::
python3 - <<'END'
from pathlib import Path
img=Path("out/NeoST Megademo.st").read_bytes()
cube=Path('out/faces.lz').read_bytes()
assert b"".join(img[k*9216:(k+1)*9216] for k in range(33,68,5))[:len(cube)]==cube
for pos,k in enumerate(('ART1','vol','auto','ART3','ART4','ART5','cosmos','ART6','ART7')):
    offset=(34+5*pos if pos<7 else 40+4*pos)*9216
    assert img[offset:offset+36864]==Path(f"out/{k}.PIC").read_bytes()
END
