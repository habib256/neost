# Community 383

> 10 nodes

## Key Concepts

- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (5 shared connections)
- [Community 38](Community_38.md) (5 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 402](Community_402.md) (1 shared connections)
- [Community 32](Community_32.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 270](Community_270.md) (1 shared connections)
- [Community 191](Community_191.md) (1 shared connections)
- [Community 116](Community_116.md) (1 shared connections)
- [Community 18](Community_18.md) (1 shared connections)
- [Community 114](Community_114.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 22 (56%)
- INFERRED: 17 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*