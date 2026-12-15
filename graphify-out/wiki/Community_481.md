# Community 481

> 41 nodes

## Key Concepts

- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosBytes()** (5 connections) — `src/io/Fdc.cpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.applyFastFdc()** (4 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosCycles()** (4 connections) — `src/io/Fdc.cpp`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **.fdcClearIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **.updateWriteSectors()** (3 connections) — `src/io/Fdc.hpp`
- *... and 16 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (39 shared connections)
- [Community 499](Community_499.md) (20 shared connections)
- [Community 100](Community_100.md) (9 shared connections)
- [Community 140](Community_140.md) (6 shared connections)
- [Community 136](Community_136.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 472](Community_472.md) (3 shared connections)
- [Community 116](Community_116.md) (2 shared connections)
- [Community 162](Community_162.md) (2 shared connections)
- [Community 548](Community_548.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 98 (58%)
- INFERRED: 71 (42%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*