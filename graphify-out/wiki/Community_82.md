# Community 82

> 48 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **.fifoPush()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **testAcsiTransfer()** (10 connections) — `tests/acsi_transfer_logic.cpp`
- **.dataLen()** (9 connections) — `src/io/Acsi.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **.megaSteCacheFlushIfEnabled()** (9 connections) — `src/core/Bus.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **.setFdcLine()** (5 connections) — `src/io/Mfp.hpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **size_t** (4 connections)
- *... and 23 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (41 shared connections)
- [Community 103](Community_103.md) (20 shared connections)
- [Community 39](Community_39.md) (19 shared connections)
- [Community 88](Community_88.md) (13 shared connections)
- [Community 548](Community_548.md) (9 shared connections)
- [Community 18](Community_18.md) (7 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 117](Community_117.md) (4 shared connections)
- [Community 37](Community_37.md) (3 shared connections)
- [Community 653](Community_653.md) (3 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 435](Community_435.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/StxImage.hpp`
- `tests/acsi_transfer_logic.cpp`

## Audit Trail

- EXTRACTED: 99 (46%)
- INFERRED: 114 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*