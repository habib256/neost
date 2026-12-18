# NeoST Megademo

The working version runs for ten minutes and twenty seconds. [PLAN.md](PLAN.md) describes the next fifteen-minute production, including the motherboard fly-through and articulated 3D animals. Start there when resuming work. The eagle, horse and butterfly are articulated, flat-shaded 3D models, followed by the Solid Dreams polyhedra; the motherboard fly-through and the other new scenes have not been started.

- [Current production and timeline](VERSION-10MIN.md)
- [Scope and limitations](BILAN.md)
- [ST captures](tests/NeoST-Megademo-ST.png) and [STE captures](tests/NeoST-Megademo-STE.png)
- [Previous test results](tests/verification.txt)

## Build from this directory

Use Python 3 with Pillow, a native C and C++ compiler (`cc`, `c++`), liblz4, mtools, m68k-elf GCC and binutils, and vasm with Motorola syntax. The reference build used Pillow 13.0.0, GCC 16.2.0 and vasm 1.9d. The lettering generator reads two free fonts shipped in `polices/` under the SIL Open Font License 1.1: Rubik (title, The Rubik Project Authors) and Nunito (credits, The Nunito Project Authors). Atari ROMs are external dependencies.

The local workspace has an ignored copy of the assembler in .local/. On another machine use VASM to select an installed executable or build the same revision separately.

```sh
git clone https://github.com/Leffmann/vasm.git .local/vasm
git -C .local/vasm checkout 685a87e5ed14285350ccdb6581c9771bc8df6c7d
make -C .local/vasm CPU=m68k SYNTAX=mot
export VASM="$PWD/.local/vasm/vasmm68k_mot"
```

```sh
./build.sh
shasum -a 256 -c tests/SHA256SUMS
```

The program checksum identifies the current version. Generated files in out/ and export/ are disposable. The floppy includes fixed disk locations for the gallery. Use the complete image and mount a copy.

```sh
work=$(mktemp -d)
cp 'out/NeoST Megademo.st' "$work/demo.st"
(cd .. && ./build/neost --no-config roms/tos104uk.img "$work/demo.st")
```

To preview the vertical shooter on a loop after a full build, use the commands below. The second assembly restores the full show in `out/`. The preview keeps the music and scroll running across loops.

```sh
export VASM="${VASM:-$PWD/.local/vasmm68k_mot}"
OPTIONS=-DESSAI_CALDEIRA=1 sh show.sh
cp 'out/NeoST Megademo.st' out/Caldeira.st
sh show.sh
(cd .. && ./build/neost --no-config roms/tos104uk.img neostmegademo/out/Caldeira.st)
```

Tune the animals without an emulator. The native preview runs the same integer code as the 68000 version:

```sh
python3 faune3d.py && python3 apercu.py 1000 2000 50 /tmp/horse.png 5
```

Measure the real picture rate of every part with `python3 cadence.py`. Add `OPTIONS=-DPAS=1` to `sh show.sh` to render at fixed dates, which makes two builds comparable pixel by pixel. pack.py refuses a program above 944,800 bytes in memory, the largest size tested with TOS 2.06 and EmuTOS on a 1 MB machine.

The web page offers this demo from its own copy. After a new build, refresh it:

```sh
cp 'out/NeoST Megademo.st' '../disks/etalons/demos/NeoST Megademo - NeoST (ST 1MB).st'
```

Run `./verify.sh ..` with the parent NeoST headless build and local tos104uk.img and tos162uk.img. Allow at least 1.5 GiB free for temporary screenshots and sound. This refreshes the contact sheets in tests/. The separate six-second road measurement is recorded in the historical log. It ends with `sortie.sh`, which also runs alone (`sh sortie.sh .. [disk]`): Space during a picture read must give the timer C back to TOS, fast mouse moves must not end the demo, and Space must still work while the mouse moves.

## Source map

| Area | Files |
|---|---|
| Entry, display, timing | Direct.s, Kinetic.s, Sequence.s, Spectrum.s, systeme.i |
| Physics and flight | cube.c, finalgen.py, terrain.py, landscape.c |
| Animals and solids: models, engine, 68000 loops, native preview | faune3d.py, faune.h, poly.s, apercu.c, apercu.py, cadence.py |
| Lake, morph, vortex, memory cube | spectacle.c, worlds.py, artwork.py, showgen.py |
| Road and scenery | Route.s, Riviera.s, route.py, riviera.py |
| Vertical shooter | Caldera.s, caldera.c, blocs.s, caldera.py |
| Lettering and credits | Bandeau.s, Forge.s, forge.py, lettering.py, scroll.txt, references.txt |
| Music | Replay.s, flight_music.py |
| Images and disk layout | gallery.py (via ../src/util/Spectrum512 and ../tools/spectrum512.cpp), Ligne512.s, regle.py, show.sh, pack.py, unpack.s |
| Build and regression tests | build.sh, compile.sh, verify.sh, check.py, sortie.sh |

Keep this project separate from emulator code. Keep the photograph attribution in VERSION-10MIN.md.

bestiaire.py holds the former dotted silhouettes. It is kept as a reference and is no longer part of the build.
