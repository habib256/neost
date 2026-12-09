# Community 296

> 48 nodes

## Key Concepts

- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **DEV.md — Guide développeur NeoST** (14 connections) — `DEV.md`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **.mmioSlotFor()** (8 connections) — `src/core/Bus.hpp`
- **.setTtGpipLine()** (8 connections) — `src/io/Mfp.hpp`
- **Architecture** (8 connections) — `DEV.md`
- **MmuGlue** (7 connections) — `src/core/MmuGlue.hpp`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **Référence d’implémentation : composant NeoST ↔ Hatari** (7 connections) — `DEV.md`
- **.mmioTableDisjoint()** (6 connections) — `src/core/Bus.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **.syncTtPaletteToSt()** (5 connections) — `src/core/Bus.hpp`
- **.resetGlue()** (5 connections) — `src/core/Shifter.hpp`
- **Bus::mmioTableSize()** (5 connections) — `src/core/Bus.cpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- **.reset()** (5 connections) — `src/io/TtScsi.hpp`
- **A31 — le dispatch MMIO devient une table, et sa cohérence est PROUVÉE (2026-08-28)** (5 connections) — `CHANGELOG.md`
- **.updateIpl()** (4 connections) — `src/core/Cpu68k.hpp`
- **.trap()** (4 connections) — `src/io/GemdosHd.hpp`
- **.mbit()** (4 connections) — `src/core/Bus.hpp`
- **.mmioChipAt()** (4 connections) — `src/core/Bus.hpp`
- *... and 23 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (18 shared connections)
- [Community 61](Community_61.md) (18 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 91](Community_91.md) (6 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 124](Community_124.md) (4 shared connections)
- [Community 460](Community_460.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 118](Community_118.md) (3 shared connections)
- [Community 74](Community_74.md) (3 shared connections)
- [Community 5](Community_5.md) (3 shared connections)
- [Community 447](Community_447.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`
- `src/io/TtRtc.cpp`
- `src/io/TtRtc.hpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 90 (51%)
- INFERRED: 87 (49%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*