# Community 122

> 28 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.megaSteCacheFlushIfEnabled()** (9 connections) — `src/core/Bus.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.wrMsteCtl()** (5 connections) — `src/core/Bus.hpp`
- **GemdosHd::flushCache()** (5 connections) — `src/io/GemdosHd.cpp`
- **.megaSteCacheFlush()** (4 connections) — `src/core/Bus.hpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- **size_t** (3 connections)
- **Patchs TOS : ce qu'ils contournent (audit du 2026-11-04)** (3 connections) — `docs/HATARI_AUTOMATION.md`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.byteCount()** (2 connections) — `src/io/Acsi.hpp`
- **.setIcdOk()** (2 connections) — `src/io/Acsi.hpp`
- **.megaSteCacheEnabled()** (2 connections) — `src/core/Bus.hpp`
- *... and 3 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (25 shared connections)
- [Community 103](Community_103.md) (12 shared connections)
- [Community 23](Community_23.md) (6 shared connections)
- [Community 80](Community_80.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 548](Community_548.md) (3 shared connections)
- [Community 175](Community_175.md) (2 shared connections)
- [Community 7](Community_7.md) (2 shared connections)
- [Community 201](Community_201.md) (2 shared connections)
- [Community 37](Community_37.md) (2 shared connections)
- [Community 508](Community_508.md) (2 shared connections)
- [Community 125](Community_125.md) (1 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`

## Audit Trail

- EXTRACTED: 52 (49%)
- INFERRED: 55 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*