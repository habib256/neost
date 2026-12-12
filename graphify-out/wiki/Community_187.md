# Community 187

> 63 nodes

## Key Concepts

- **.read8()** (63 connections) — `src/io/Fdc.hpp`
- **Rig** (19 connections) — `tests/fdc_register_logic.cpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (5 connections) — `src/io/Fdc.hpp`
- **.finish()** (5 connections) — `tests/fdc_register_logic.cpp`
- **GemdosHd::flushCache()** (5 connections) — `src/io/GemdosHd.cpp`
- **.peripheralReset()** (4 connections) — `src/core/Bus.hpp`
- **.rdFdc()** (4 connections) — `src/core/Bus.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.dmaResetFifo()** (4 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (4 connections) — `src/io/Fdc.hpp`
- **.onVbl()** (4 connections) — `src/core/Machine.hpp`
- **hasStxSignature()** (4 connections) — `src/io/Fdc.cpp`
- **size_t** (4 connections)
- **.megaSteCacheFlush()** (3 connections) — `src/core/Bus.hpp`
- **.acsiDmaTransfer()** (3 connections) — `src/io/Fdc.hpp`
- *... and 38 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (56 shared connections)
- [Community 287](Community_287.md) (14 shared connections)
- [Community 103](Community_103.md) (12 shared connections)
- [Community 41](Community_41.md) (10 shared connections)
- [Community 467](Community_467.md) (6 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 9](Community_9.md) (5 shared connections)
- [Community 19](Community_19.md) (4 shared connections)
- [Community 548](Community_548.md) (4 shared connections)
- [Community 25](Community_25.md) (3 shared connections)
- [Community 499](Community_499.md) (3 shared connections)
- [Community 27](Community_27.md) (2 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 112 (44%)
- INFERRED: 144 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*