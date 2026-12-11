# Community 95

> 35 nodes

## Key Concepts

- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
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
- **.readTtSccDma()** (4 connections) — `src/core/Bus.hpp`
- **.syncTtSccDmaIrq()** (4 connections) — `src/core/Bus.hpp`
- **.mbit()** (4 connections) — `src/core/Bus.hpp`
- **.mmioChipAt()** (4 connections) — `src/core/Bus.hpp`
- **size_t** (4 connections)
- **Bus** (4 connections)
- **A31 — le dispatch MMIO devient une table, et sa cohérence est PROUVÉE (2026-08-28)** (4 connections) — `CHANGELOG.md`
- **.resetTtSccDma()** (3 connections) — `src/core/Bus.hpp`
- **Bus::resetTtSccDma()** (3 connections) — `src/core/Bus.cpp`
- *... and 10 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (21 shared connections)
- [Community 460](Community_460.md) (12 shared connections)
- [Community 19](Community_19.md) (5 shared connections)
- [Community 245](Community_245.md) (4 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 88](Community_88.md) (4 shared connections)
- [Community 504](Community_504.md) (3 shared connections)
- [Community 20](Community_20.md) (3 shared connections)
- [Community 62](Community_62.md) (3 shared connections)
- [Community 5](Community_5.md) (3 shared connections)
- [Community 357](Community_357.md) (3 shared connections)
- [Community 10](Community_10.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/MmuGlue.hpp`
- `src/io/TtRtc.hpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 70 (52%)
- INFERRED: 64 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*