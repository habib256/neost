# Community 114

> 29 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **testAcsiTransfer()** (10 connections) — `tests/acsi_transfer_logic.cpp`
- **.dataLen()** (9 connections) — `src/io/Acsi.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **.megaSteCacheFlushIfEnabled()** (9 connections) — `src/core/Bus.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.mediaCopyBytes()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **hasStxSignature()** (4 connections) — `src/io/Fdc.cpp`
- **size_t** (4 connections)
- **.noteFifoFlush()** (3 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- **SCSI du TT** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 4 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (29 shared connections)
- [Community 103](Community_103.md) (21 shared connections)
- [Community 548](Community_548.md) (10 shared connections)
- [Community 23](Community_23.md) (9 shared connections)
- [Community 276](Community_276.md) (8 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 460](Community_460.md) (4 shared connections)
- [Community 653](Community_653.md) (3 shared connections)
- [Community 39](Community_39.md) (3 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 221](Community_221.md) (2 shared connections)
- [Community 283](Community_283.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`

## Audit Trail

- EXTRACTED: 62 (41%)
- INFERRED: 89 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*