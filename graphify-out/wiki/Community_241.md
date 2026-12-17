# Community 241

> 51 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **.fifoPush()** (11 connections) — `src/io/Fdc.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **testAcsiTransfer()** (10 connections) — `tests/acsi_transfer_logic.cpp`
- **.dataLen()** (9 connections) — `src/io/Acsi.hpp`
- **.status()** (9 connections) — `src/io/Acsi.hpp`
- **.megaSteCacheFlushIfEnabled()** (9 connections) — `src/core/Bus.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.acsiDmaTransfer()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- *... and 26 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (40 shared connections)
- [Community 499](Community_499.md) (24 shared connections)
- [Community 103](Community_103.md) (21 shared connections)
- [Community 382](Community_382.md) (18 shared connections)
- [Community 548](Community_548.md) (12 shared connections)
- [Community 157](Community_157.md) (7 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 405](Community_405.md) (3 shared connections)
- [Community 9](Community_9.md) (3 shared connections)
- [Community 230](Community_230.md) (3 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`
- `tests/acsi_transfer_logic.cpp`

## Audit Trail

- EXTRACTED: 102 (42%)
- INFERRED: 138 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*