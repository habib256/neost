# Community 140

> 34 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **GemdosHd::flushCache()** (5 connections) — `src/io/GemdosHd.cpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.isWrite()** (4 connections) — `src/io/Acsi.hpp`
- **size_t** (4 connections)
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadAddress()** (3 connections) — `src/io/Fdc.hpp`
- **.writeTrackBuffer()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- *... and 9 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (20 shared connections)
- [Community 103](Community_103.md) (12 shared connections)
- [Community 499](Community_499.md) (11 shared connections)
- [Community 100](Community_100.md) (7 shared connections)
- [Community 49](Community_49.md) (7 shared connections)
- [Community 52](Community_52.md) (7 shared connections)
- [Community 548](Community_548.md) (6 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 451](Community_451.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 268](Community_268.md) (2 shared connections)
- [Community 412](Community_412.md) (2 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`

## Audit Trail

- EXTRACTED: 61 (44%)
- INFERRED: 77 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*