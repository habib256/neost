# Community 281

> 68 nodes

## Key Concepts

- **.write8()** (88 connections) — `src/io/Fdc.hpp`
- **.read8()** (63 connections) — `src/io/Fdc.hpp`
- **Rig** (23 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **testAcsiTransfer()** (10 connections) — `tests/acsi_transfer_logic.cpp`
- **.dataLen()** (9 connections) — `src/io/Acsi.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **.refreshDriveSide()** (8 connections) — `src/io/Fdc.hpp`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.reg()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.read()** (5 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **3.4 Son — YM2149, DMA STE, Microwire** (5 connections) — `TODO.md`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.mode()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.data()** (4 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.setFalconWiring()** (4 connections) — `src/io/Mfp.hpp`
- *... and 43 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (53 shared connections)
- [Community 103](Community_103.md) (12 shared connections)
- [Community 39](Community_39.md) (11 shared connections)
- [Community 548](Community_548.md) (9 shared connections)
- [Community 178](Community_178.md) (8 shared connections)
- [Community 14](Community_14.md) (7 shared connections)
- [Community 207](Community_207.md) (5 shared connections)
- [Community 245](Community_245.md) (5 shared connections)
- [Community 200](Community_200.md) (5 shared connections)
- [Community 159](Community_159.md) (5 shared connections)
- [Community 125](Community_125.md) (5 shared connections)
- [Community 180](Community_180.md) (5 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`

## Audit Trail

- EXTRACTED: 102 (30%)
- INFERRED: 234 (70%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*