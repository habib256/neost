# Community 120

> 36 nodes

## Key Concepts

- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Bus::peripheralReset()** (15 connections) — `src/core/Bus.cpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **Architecture** (8 connections) — `DEV.md`
- **MmuGlue** (7 connections) — `src/core/MmuGlue.hpp`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.mmioTableDisjoint()** (6 connections) — `src/core/Bus.hpp`
- **.steVpaVoidWait()** (6 connections) — `src/core/Bus.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **.syncTtPaletteToSt()** (5 connections) — `src/core/Bus.hpp`
- **.resetGlue()** (5 connections) — `src/core/Shifter.hpp`
- **Bus::mmioTableSize()** (5 connections) — `src/core/Bus.cpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- **A31 — le dispatch MMIO devient une table, et sa cohérence est PROUVÉE (2026-08-28)** (5 connections) — `CHANGELOG.md`
- **.mbit()** (4 connections) — `src/core/Bus.hpp`
- **.mmioChipAt()** (4 connections) — `src/core/Bus.hpp`
- **.reset()** (4 connections) — `src/io/TtScsi.hpp`
- **ttBitmapPalette()** (4 connections) — `src/core/BitmapView.cpp`
- **size_t** (4 connections)
- **Bus** (4 connections)
- *... and 11 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (17 shared connections)
- [Community 406](Community_406.md) (12 shared connections)
- [Community 573](Community_573.md) (6 shared connections)
- [Community 5](Community_5.md) (5 shared connections)
- [Community 124](Community_124.md) (4 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 98](Community_98.md) (3 shared connections)
- [Community 51](Community_51.md) (3 shared connections)
- [Community 405](Community_405.md) (3 shared connections)
- [Community 357](Community_357.md) (3 shared connections)
- [Community 175](Community_175.md) (2 shared connections)
- [Community 85](Community_85.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.hpp`
- `src/io/TtRtc.hpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 72 (48%)
- INFERRED: 79 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*