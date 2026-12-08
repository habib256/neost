# Community 212

> 20 nodes

## Key Concepts

- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **.updateWriteSectors()** (3 connections) — `src/io/Fdc.hpp`
- **.updateWriteTrack()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadSectors()** (2 connections) — `src/io/Fdc.hpp`
- **.updateReadTrack()** (2 connections) — `src/io/Fdc.hpp`
- **.updateRestore()** (2 connections) — `src/io/Fdc.hpp`
- **.updateSeek()** (2 connections) — `src/io/Fdc.hpp`
- **.updateStep()** (2 connections) — `src/io/Fdc.hpp`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (24 shared connections)
- [Community 114](Community_114.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 117](Community_117.md) (2 shared connections)
- [Community 153](Community_153.md) (2 shared connections)
- [Community 276](Community_276.md) (1 shared connections)
- [Community 152](Community_152.md) (1 shared connections)
- [Community 551](Community_551.md) (1 shared connections)
- [Community 495](Community_495.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 270](Community_270.md) (1 shared connections)
- [Community 39](Community_39.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 45 (58%)
- INFERRED: 32 (42%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*