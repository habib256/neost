# Community 317

> 44 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **SaveSector** (15 connections) — `src/io/StxImage.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **GemdosHd::flushCache()** (5 connections) — `src/io/GemdosHd.cpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **size_t** (4 connections)
- **.acsiDmaTransfer()** (3 connections) — `src/io/Fdc.hpp`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadAddress()** (3 connections) — `src/io/Fdc.hpp`
- **.writeTrackBuffer()** (3 connections) — `src/io/Fdc.hpp`
- **.onVbl()** (3 connections) — `src/core/Machine.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- **Patchs TOS : ce qu'ils contournent (audit du 2026-11-04)** (3 connections) — `docs/HATARI_AUTOMATION.md`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (2 connections) — `src/io/Fdc.hpp`
- *... and 19 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (19 shared connections)
- [Community 23](Community_23.md) (11 shared connections)
- [Community 103](Community_103.md) (11 shared connections)
- [Community 99](Community_99.md) (7 shared connections)
- [Community 644](Community_644.md) (5 shared connections)
- [Community 44](Community_44.md) (5 shared connections)
- [Community 117](Community_117.md) (4 shared connections)
- [Community 548](Community_548.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 67](Community_67.md) (2 shared connections)
- [Community 492](Community_492.md) (2 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 73 (54%)
- INFERRED: 62 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*