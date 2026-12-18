# Community 462

> 22 nodes

## Key Concepts

- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **.updateWriteSectors()** (3 connections) — `src/io/Fdc.hpp`
- **.updateWriteTrack()** (3 connections) — `src/io/Fdc.hpp`
- **DSP56001 — écarts de `dsp_cpu.c`/`dsp_core.c` corrigés d'après le manuel** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateReadSectors()** (2 connections) — `src/io/Fdc.hpp`
- **.updateReadTrack()** (2 connections) — `src/io/Fdc.hpp`
- **.updateRestore()** (2 connections) — `src/io/Fdc.hpp`
- **.updateSeek()** (2 connections) — `src/io/Fdc.hpp`
- **.updateStep()** (2 connections) — `src/io/Fdc.hpp`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (25 shared connections)
- [Community 206](Community_206.md) (4 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 67](Community_67.md) (2 shared connections)
- [Community 116](Community_116.md) (2 shared connections)
- [Community 51](Community_51.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 314](Community_314.md) (1 shared connections)
- [Community 7](Community_7.md) (1 shared connections)
- [Community 152](Community_152.md) (1 shared connections)
- [Community 478](Community_478.md) (1 shared connections)
- [Community 273](Community_273.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 45 (56%)
- INFERRED: 36 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*