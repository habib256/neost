# Community 394

> 14 nodes

## Key Concepts

- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.rdFalconNvram()** (4 connections) — `src/core/Bus.hpp`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.lmcYmFactor()** (3 connections) — `src/core/DmaSound.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (6 shared connections)
- [Community 9](Community_9.md) (4 shared connections)
- [Community 28](Community_28.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 405](Community_405.md) (1 shared connections)
- [Community 116](Community_116.md) (1 shared connections)
- [Community 13](Community_13.md) (1 shared connections)
- [Community 6](Community_6.md) (1 shared connections)
- [Community 592](Community_592.md) (1 shared connections)
- [Community 85](Community_85.md) (1 shared connections)
- [Community 51](Community_51.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 26 (54%)
- INFERRED: 22 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*