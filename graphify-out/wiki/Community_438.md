# Community 438

> 30 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (18 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.fifoPush()** (13 connections) — `src/io/Fdc.hpp`
- **dmaAddressMask()** (12 connections) — `src/io/Fdc.cpp`
- **.billDmaCycles()** (11 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **Fdc::onFalconScsiEvent()** (10 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::flushPartialFifo()** (5 connections) — `src/io/Fdc.cpp`
- **diskDmaCapacity()** (5 connections) — `src/io/Fdc.cpp`
- **dmaMaskAddressHigh()** (5 connections) — `src/io/Fdc.cpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **Fdc::prefetchWrite()** (4 connections) — `src/io/Fdc.cpp`
- **.dmaStatusWord()** (3 connections) — `src/io/Fdc.hpp`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 5 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (42 shared connections)
- [Community 158](Community_158.md) (10 shared connections)
- [Community 103](Community_103.md) (9 shared connections)
- [Community 548](Community_548.md) (7 shared connections)
- [Community 752](Community_752.md) (6 shared connections)
- [Community 587](Community_587.md) (6 shared connections)
- [Community 244](Community_244.md) (4 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 505](Community_505.md) (2 shared connections)
- [Community 102](Community_102.md) (2 shared connections)
- [Community 61](Community_61.md) (2 shared connections)
- [Community 431](Community_431.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 68 (46%)
- INFERRED: 79 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*