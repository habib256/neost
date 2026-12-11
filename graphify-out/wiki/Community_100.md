# Community 100

> 30 nodes

## Key Concepts

- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setFdcLine()** (5 connections) — `src/io/Mfp.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.isWrite()** (4 connections) — `src/io/Acsi.hpp`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **.acsiDmaTransfer()** (3 connections) — `src/io/Fdc.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- **Fdc::clearHdcIrq()** (3 connections) — `src/io/Fdc.cpp`
- **Fdc::fdcClearIrq()** (3 connections) — `src/io/Fdc.cpp`
- **Fdc::onAcsiIrq()** (3 connections) — `src/io/Fdc.cpp`
- **Patchs TOS : ce qu'ils contournent (audit du 2026-11-04)** (3 connections) — `docs/HATARI_AUTOMATION.md`
- **Écarts voulus — ne pas réaligner** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.acsiDmaTransfer()** (2 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (2 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (2 connections) — `src/io/Fdc.hpp`
- **.onAcsiIrq()** (2 connections) — `src/io/Fdc.hpp`
- **.updateWriteSectors()** (2 connections) — `src/io/Fdc.hpp`
- **.updateWriteTrack()** (2 connections) — `src/io/Fdc.hpp`
- *... and 5 more nodes in this community*

## Relationships

- [Community 12](Community_12.md) (24 shared connections)
- [Community 103](Community_103.md) (13 shared connections)
- [Community 9](Community_9.md) (11 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 264](Community_264.md) (4 shared connections)
- [Community 548](Community_548.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 621](Community_621.md) (1 shared connections)
- [Community 27](Community_27.md) (1 shared connections)
- [Community 51](Community_51.md) (1 shared connections)
- [Community 152](Community_152.md) (1 shared connections)
- [Community 605](Community_605.md) (1 shared connections)

## Source Files

- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 48 (44%)
- INFERRED: 61 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*