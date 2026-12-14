# Community 82

> 32 nodes

## Key Concepts

- **.write8()** (20 connections) — `src/core/Shifter.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **.setTtGpipLine()** (8 connections) — `src/io/Mfp.hpp`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.mmioTableDisjoint()** (6 connections) — `src/core/Bus.hpp`
- **.renderTtLine()** (6 connections) — `src/core/Shifter.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **.syncTtPaletteToSt()** (5 connections) — `src/core/Bus.hpp`
- **.wrShifter()** (5 connections) — `src/core/Bus.hpp`
- **Bus::mmioTableSize()** (5 connections) — `src/core/Bus.cpp`
- **Bus::Bus()** (4 connections) — `src/core/Bus.cpp`
- **.mbit()** (4 connections) — `src/core/Bus.hpp`
- **.mmioChipAt()** (4 connections) — `src/core/Bus.hpp`
- **Bus::syncTtSccDmaIrq()** (4 connections) — `src/core/Bus.cpp`
- **ttBitmapPalette()** (4 connections) — `src/core/BitmapView.cpp`
- **size_t** (4 connections)
- **Bus** (4 connections)
- **A31 — le dispatch MMIO devient une table, et sa cohérence est PROUVÉE (2026-08-28)** (4 connections) — `CHANGELOG.md`
- **.ttVideoPalette()** (3 connections) — `src/core/Bus.hpp`
- *... and 7 more nodes in this community*

## Relationships

- [Community 556](Community_556.md) (18 shared connections)
- [Community 14](Community_14.md) (17 shared connections)
- [Community 5](Community_5.md) (8 shared connections)
- [Community 124](Community_124.md) (4 shared connections)
- [Community 332](Community_332.md) (4 shared connections)
- [Community 167](Community_167.md) (4 shared connections)
- [Community 24](Community_24.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 118](Community_118.md) (3 shared connections)
- [Community 757](Community_757.md) (3 shared connections)
- [Community 357](Community_357.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Shifter.hpp`
- `src/io/Mfp.hpp`
- `src/io/TtRtc.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 65 (44%)
- INFERRED: 83 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*