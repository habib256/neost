# Community 531

> 12 nodes

## Key Concepts

- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **DSP56001 — écarts de `dsp_cpu.c`/`dsp_core.c` corrigés d'après le manuel** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 499](Community_499.md) (5 shared connections)
- [Community 12](Community_12.md) (4 shared connections)
- [Community 382](Community_382.md) (2 shared connections)
- [Community 474](Community_474.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 241](Community_241.md) (1 shared connections)
- [Community 736](Community_736.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 496](Community_496.md) (1 shared connections)
- [Community 268](Community_268.md) (1 shared connections)
- [Community 133](Community_133.md) (1 shared connections)
- [Community 179](Community_179.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 23 (55%)
- INFERRED: 19 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*