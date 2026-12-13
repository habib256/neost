# Community 353

> 13 nodes

## Key Concepts

- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **.onFalconScsiEvent()** (2 connections) — `src/io/Fdc.hpp`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (7 shared connections)
- [Community 499](Community_499.md) (3 shared connections)
- [Community 677](Community_677.md) (3 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 408](Community_408.md) (2 shared connections)
- [Community 85](Community_85.md) (1 shared connections)
- [Community 541](Community_541.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 162](Community_162.md) (1 shared connections)
- [Community 481](Community_481.md) (1 shared connections)
- [Community 394](Community_394.md) (1 shared connections)
- [Community 252](Community_252.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 24 (55%)
- INFERRED: 20 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*