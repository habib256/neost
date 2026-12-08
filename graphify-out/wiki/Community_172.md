# Community 172

> 34 nodes

## Key Concepts

- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **.mmioSlotFor()** (8 connections) — `src/core/Bus.hpp`
- **MmuGlue** (7 connections) — `src/core/MmuGlue.hpp`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.mmioTableDisjoint()** (6 connections) — `src/core/Bus.hpp`
- **.steVpaVoidWait()** (6 connections) — `src/core/Bus.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **.syncTtPaletteToSt()** (5 connections) — `src/core/Bus.hpp`
- **.wrShifter()** (5 connections) — `src/core/Bus.hpp`
- **Bus::mmioTableSize()** (5 connections) — `src/core/Bus.cpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- **Shifter::beginTtFrame()** (5 connections) — `src/core/Shifter.cpp`
- **A31 — le dispatch MMIO devient une table, et sa cohérence est PROUVÉE (2026-08-28)** (5 connections) — `CHANGELOG.md`
- **Bus::Bus()** (4 connections) — `src/core/Bus.cpp`
- **.mbit()** (4 connections) — `src/core/Bus.hpp`
- **.mmioChipAt()** (4 connections) — `src/core/Bus.hpp`
- **.reset()** (4 connections) — `src/io/TtScsi.hpp`
- **size_t** (4 connections)
- **Bus** (4 connections)
- **.resetTtSccDma()** (3 connections) — `src/core/Bus.hpp`
- **.ttVideoPalette()** (3 connections) — `src/core/Bus.hpp`
- *... and 9 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (17 shared connections)
- [Community 553](Community_553.md) (14 shared connections)
- [Community 34](Community_34.md) (8 shared connections)
- [Community 101](Community_101.md) (5 shared connections)
- [Community 248](Community_248.md) (3 shared connections)
- [Community 189](Community_189.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 5](Community_5.md) (3 shared connections)
- [Community 653](Community_653.md) (3 shared connections)
- [Community 357](Community_357.md) (3 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 124](Community_124.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.cpp`
- `src/io/TtRtc.hpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 68 (53%)
- INFERRED: 60 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*