# Community 154

> 28 nodes

## Key Concepts

- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **MmuGlue** (7 connections) — `src/core/MmuGlue.hpp`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- **.steVpaVoidWait()** (6 connections) — `src/core/Bus.hpp`
- **.mmioTableDisjoint()** (5 connections) — `src/core/Bus.hpp`
- **.syncTtPaletteToSt()** (5 connections) — `src/core/Bus.hpp`
- **A31 — le dispatch MMIO devient une table, et sa cohérence est PROUVÉE (2026-08-28)** (5 connections) — `CHANGELOG.md`
- **.updateIpl()** (4 connections) — `src/core/Cpu68k.hpp`
- **.mbit()** (4 connections) — `src/core/Bus.hpp`
- **Bus::mmioTableSize()** (4 connections) — `src/core/Bus.cpp`
- **ttBitmapPalette()** (4 connections) — `src/core/BitmapView.cpp`
- **size_t** (4 connections)
- **L'élection de l'exception MFP : la règle chronologique existait mais ne pouvait jamais s'appliquer (2026-09-02)** (4 connections) — `CHANGELOG.md`
- **.mmioChipAt()** (3 connections) — `src/core/Bus.hpp`
- **.ttVideoPalette()** (3 connections) — `src/core/Bus.hpp`
- **Le Bus** (3 connections) — `DEV.md`
- **.read8()** (2 connections) — `src/core/MmuGlue.hpp`
- **.write8()** (2 connections) — `src/core/MmuGlue.hpp`
- **.select()** (2 connections) — `src/io/TtRtc.hpp`
- **hi** (1 connections) — `src/core/Bus.hpp`
- **lo** (1 connections) — `src/core/Bus.hpp`
- *... and 3 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (16 shared connections)
- [Community 32](Community_32.md) (9 shared connections)
- [Community 41](Community_41.md) (6 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 124](Community_124.md) (3 shared connections)
- [Community 120](Community_120.md) (3 shared connections)
- [Community 357](Community_357.md) (3 shared connections)
- [Community 405](Community_405.md) (2 shared connections)
- [Community 255](Community_255.md) (2 shared connections)
- [Community 5](Community_5.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 327](Community_327.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/MmuGlue.hpp`
- `src/io/TtRtc.hpp`

## Audit Trail

- EXTRACTED: 48 (48%)
- INFERRED: 53 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*