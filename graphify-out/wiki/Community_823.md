# Community 823

> 16 nodes

## Key Concepts

- **.write8()** (17 connections) — `src/core/Videl.hpp`
- **17. Falcon030 — socle, 68040, DSP56001, Crossbar, IDE et NVRAM, SCSI, VIDEL** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **VIDEL — `Videl.cpp` ↔ `falcon/videl.c` @ a03cd7c3 (ne pas réaligner)** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.counter()** (4 connections) — `src/core/Videl.hpp`
- **.beginVidelFrame()** (3 connections) — `src/core/Shifter.hpp`
- **.beforeFirstFetch()** (3 connections) — `src/core/Videl.hpp`
- **.writeSt8260()** (3 connections) — `src/core/Videl.hpp`
- **DSP56001 — écarts de `dsp_cpu.c`/`dsp_core.c` corrigés d'après le manuel** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.latchMode()** (2 connections) — `src/core/Videl.hpp`
- **.logBorder()** (2 connections) — `src/core/Videl.hpp`
- **.repaintLate()** (2 connections) — `src/core/Videl.hpp`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Bande passante de la ST-RAM en True Color : NemBench 2.1 (écart voulu, ne pas réaligner)** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **DSP56001 — débit du port hôte et du calcul interne : DSPBench 3.0b** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 284](Community_284.md) (8 shared connections)
- [Community 82](Community_82.md) (7 shared connections)
- [Community 129](Community_129.md) (3 shared connections)
- [Community 5](Community_5.md) (2 shared connections)
- [Community 605](Community_605.md) (2 shared connections)
- [Community 133](Community_133.md) (2 shared connections)
- [Community 460](Community_460.md) (2 shared connections)
- [Community 182](Community_182.md) (1 shared connections)
- [Community 505](Community_505.md) (1 shared connections)
- [Community 12](Community_12.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 244](Community_244.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/Shifter.hpp`
- `src/core/Videl.hpp`

## Audit Trail

- EXTRACTED: 22 (46%)
- INFERRED: 26 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*