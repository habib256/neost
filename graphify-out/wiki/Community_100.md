# Community 100

> 27 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **dmaAddressMask()** (10 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.onVbl()** (4 connections) — `src/core/Machine.hpp`
- **.isWrite()** (4 connections) — `src/io/Acsi.hpp`
- **hasStxSignature()** (4 connections) — `src/io/Fdc.cpp`
- **size_t** (4 connections)
- **.acsiDmaTransfer()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadAddress()** (3 connections) — `src/io/Fdc.hpp`
- **.writeTrackBuffer()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **Fdc::onAcsiIrq()** (3 connections) — `src/io/Fdc.cpp`
- **dmaMaskAddressHigh()** (3 connections) — `src/io/Fdc.cpp`
- **Patchs TOS : ce qu'ils contournent (audit du 2026-11-04)** (3 connections) — `docs/HATARI_AUTOMATION.md`
- **.onAcsiIrq()** (2 connections) — `src/io/Fdc.hpp`
- **.byteCount()** (2 connections) — `src/io/Acsi.hpp`
- **.setIcdOk()** (2 connections) — `src/io/Acsi.hpp`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 2 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (17 shared connections)
- [Community 37](Community_37.md) (17 shared connections)
- [Community 103](Community_103.md) (14 shared connections)
- [Community 399](Community_399.md) (7 shared connections)
- [Community 41](Community_41.md) (4 shared connections)
- [Community 9](Community_9.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 548](Community_548.md) (2 shared connections)
- [Community 454](Community_454.md) (2 shared connections)
- [Community 18](Community_18.md) (1 shared connections)
- [Community 292](Community_292.md) (1 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 54 (48%)
- INFERRED: 58 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*