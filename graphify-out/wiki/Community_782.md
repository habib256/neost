# Community 782

> 44 nodes

## Key Concepts

- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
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
- **.setFdcLine()** (5 connections) — `src/io/Mfp.hpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.applyFastFdc()** (4 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosCycles()** (4 connections) — `src/io/Fdc.cpp`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **.fdcClearIrq()** (3 connections) — `src/io/Fdc.hpp`
- *... and 19 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (42 shared connections)
- [Community 51](Community_51.md) (21 shared connections)
- [Community 206](Community_206.md) (10 shared connections)
- [Community 13](Community_13.md) (8 shared connections)
- [Community 314](Community_314.md) (7 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 419](Community_419.md) (4 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 359](Community_359.md) (2 shared connections)
- [Community 177](Community_177.md) (2 shared connections)
- [Community 27](Community_27.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 103 (57%)
- INFERRED: 77 (43%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*