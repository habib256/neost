# Community 174

> 36 nodes

## Key Concepts

- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **17. Falcon030 — socle, DSP56001, Crossbar — `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **.setDriveEnabled()** (5 connections) — `src/io/Fdc.hpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.applyFastFdc()** (4 connections) — `src/io/Fdc.hpp`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **.fdcClearIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.onFalconScsiEvent()** (3 connections) — `src/io/Fdc.hpp`
- **.updateWriteSectors()** (3 connections) — `src/io/Fdc.hpp`
- **.updateWriteTrack()** (3 connections) — `src/io/Fdc.hpp`
- **.setPclkHz()** (3 connections) — `src/io/Scc.hpp`
- **cmdType()** (3 connections) — `src/io/Fdc.cpp`
- **La sélection de lecteur du PSG atteint enfin le FDC (`D-PSG`) (2026-08-25)** (3 connections) — `CHANGELOG.md`
- **.refreshDriveSide()** (2 connections) — `src/io/Fdc.hpp`
- **.updateReadSectors()** (2 connections) — `src/io/Fdc.hpp`
- *... and 11 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (25 shared connections)
- [Community 499](Community_499.md) (13 shared connections)
- [Community 100](Community_100.md) (9 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 364](Community_364.md) (2 shared connections)
- [Community 67](Community_67.md) (2 shared connections)
- [Community 48](Community_48.md) (2 shared connections)
- [Community 497](Community_497.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 481](Community_481.md) (2 shared connections)
- [Community 693](Community_693.md) (1 shared connections)
- [Community 24](Community_24.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 68 (54%)
- INFERRED: 59 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*