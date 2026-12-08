# Community 212

> 15 nodes

## Key Concepts

- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **DSP56001 — écarts de `dsp_cpu.c`/`dsp_core.c` corrigés d'après le manuel** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (9 shared connections)
- [Community 39](Community_39.md) (4 shared connections)
- [Community 153](Community_153.md) (3 shared connections)
- [Community 548](Community_548.md) (2 shared connections)
- [Community 306](Community_306.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 402](Community_402.md) (1 shared connections)
- [Community 64](Community_64.md) (1 shared connections)
- [Community 270](Community_270.md) (1 shared connections)
- [Community 191](Community_191.md) (1 shared connections)
- [Community 495](Community_495.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 29 (54%)
- INFERRED: 25 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*