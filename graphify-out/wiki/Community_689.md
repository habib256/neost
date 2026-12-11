# Community 689

> 40 nodes

## Key Concepts

- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosBytes()** (5 connections) — `src/io/Fdc.cpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.applyFastFdc()** (4 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosCycles()** (4 connections) — `src/io/Fdc.cpp`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.fdcClearIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **.updateWriteSectors()** (3 connections) — `src/io/Fdc.hpp`
- **.updateWriteTrack()** (3 connections) — `src/io/Fdc.hpp`
- **Fdc::clearHdcIrq()** (3 connections) — `src/io/Fdc.cpp`
- *... and 15 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (38 shared connections)
- [Community 23](Community_23.md) (19 shared connections)
- [Community 6](Community_6.md) (11 shared connections)
- [Community 19](Community_19.md) (8 shared connections)
- [Community 103](Community_103.md) (3 shared connections)
- [Community 281](Community_281.md) (3 shared connections)
- [Community 303](Community_303.md) (3 shared connections)
- [Community 67](Community_67.md) (3 shared connections)
- [Community 133](Community_133.md) (2 shared connections)
- [Community 28](Community_28.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 14](Community_14.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 94 (59%)
- INFERRED: 65 (41%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*