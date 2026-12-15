# Community 140

> 28 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **size_t** (4 connections)
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadAddress()** (3 connections) — `src/io/Fdc.hpp`
- **.writeTrackBuffer()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 3 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (20 shared connections)
- [Community 103](Community_103.md) (11 shared connections)
- [Community 499](Community_499.md) (10 shared connections)
- [Community 52](Community_52.md) (9 shared connections)
- [Community 100](Community_100.md) (9 shared connections)
- [Community 49](Community_49.md) (7 shared connections)
- [Community 548](Community_548.md) (7 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 451](Community_451.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 412](Community_412.md) (2 shared connections)
- [Community 405](Community_405.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 55 (40%)
- INFERRED: 84 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*