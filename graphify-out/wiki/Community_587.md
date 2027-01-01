# Community 587

> 28 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (18 connections) — `src/io/Fdc.cpp`
- **dmaAddressMask()** (12 connections) — `src/io/Fdc.cpp`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **Fdc::onFalconScsiEvent()** (10 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **GemdosHd::flushCache()** (5 connections) — `src/io/GemdosHd.cpp`
- **diskDmaCapacity()** (5 connections) — `src/io/Fdc.cpp`
- **dmaMaskAddressHigh()** (5 connections) — `src/io/Fdc.cpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **ACSI — écarts voulus (ne pas réaligner)** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **Fdc::onAcsiIrq()** (3 connections) — `src/io/Fdc.cpp`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.byteCount()** (2 connections) — `src/io/Acsi.hpp`
- **.setIcdOk()** (2 connections) — `src/io/Acsi.hpp`
- **.megaSteCacheEnabled()** (2 connections) — `src/core/Bus.hpp`
- **Bus** (2 connections)
- *... and 3 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (22 shared connections)
- [Community 14](Community_14.md) (13 shared connections)
- [Community 683](Community_683.md) (12 shared connections)
- [Community 103](Community_103.md) (10 shared connections)
- [Community 548](Community_548.md) (8 shared connections)
- [Community 158](Community_158.md) (5 shared connections)
- [Community 244](Community_244.md) (3 shared connections)
- [Community 61](Community_61.md) (3 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 10](Community_10.md) (1 shared connections)
- [Community 795](Community_795.md) (1 shared connections)
- [Community 264](Community_264.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`

## Audit Trail

- EXTRACTED: 60 (50%)
- INFERRED: 60 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*