# Community 558

> 12 nodes

## Key Concepts

- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (3 connections) — `TODO.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 499](Community_499.md) (7 shared connections)
- [Community 12](Community_12.md) (6 shared connections)
- [Community 187](Community_187.md) (3 shared connections)
- [Community 548](Community_548.md) (2 shared connections)
- [Community 472](Community_472.md) (1 shared connections)
- [Community 7](Community_7.md) (1 shared connections)
- [Community 474](Community_474.md) (1 shared connections)
- [Community 133](Community_133.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 193](Community_193.md) (1 shared connections)
- [Community 268](Community_268.md) (1 shared connections)
- [Community 116](Community_116.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 27 (60%)
- INFERRED: 18 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*