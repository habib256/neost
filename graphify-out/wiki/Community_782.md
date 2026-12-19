# Community 782

> 40 nodes

## Key Concepts

- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosBytes()** (5 connections) — `src/io/Fdc.cpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.applyFastFdc()** (4 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosCycles()** (4 connections) — `src/io/Fdc.cpp`
- **.setDriveEnabled()** (4 connections) — `src/io/Fdc.hpp`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **.fdcClearIrq()** (3 connections) — `src/io/Fdc.hpp`
- *... and 15 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (37 shared connections)
- [Community 51](Community_51.md) (19 shared connections)
- [Community 206](Community_206.md) (10 shared connections)
- [Community 6](Community_6.md) (9 shared connections)
- [Community 314](Community_314.md) (8 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 102](Community_102.md) (3 shared connections)
- [Community 419](Community_419.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 140](Community_140.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 605](Community_605.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 93 (56%)
- INFERRED: 74 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*