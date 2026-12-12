# Community 531

> 11 nodes

## Key Concepts

- **.startLine()** (10 connections) — `src/core/Videl.hpp`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.verticalFlags()** (7 connections) — `src/core/Videl.hpp`
- **.vblAtLine()** (5 connections) — `src/core/Videl.hpp`
- **VIDEL** (5 connections) — `docs/FALCON_BRINGUP.md`
- **VIDEL — `Videl.cpp` ↔ `falcon/videl.c` @ a03cd7c3 (ne pas réaligner)** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.linePixels()** (2 connections) — `src/core/Videl.hpp`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 167](Community_167.md) (5 shared connections)
- [Community 170](Community_170.md) (5 shared connections)
- [Community 162](Community_162.md) (4 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 193](Community_193.md) (1 shared connections)
- [Community 289](Community_289.md) (1 shared connections)
- [Community 225](Community_225.md) (1 shared connections)
- [Community 12](Community_12.md) (1 shared connections)
- [Community 179](Community_179.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 481](Community_481.md) (1 shared connections)
- [Community 7](Community_7.md) (1 shared connections)

## Source Files

- `docs/FALCON_BRINGUP.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Videl.hpp`

## Audit Trail

- EXTRACTED: 17 (47%)
- INFERRED: 19 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*