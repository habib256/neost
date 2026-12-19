# Community 14

> 281 nodes

## Key Concepts

- **Bus** (358 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (140 connections) — `src/core/Bus.cpp`
- **.peekMapped8()** (31 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (29 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (28 connections) — `src/core/Bus.hpp`
- **.wide32()** (24 connections) — `src/core/Bus.hpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- **.event()** (12 connections) — `src/core/FalconTrace.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.megaSteCacheFlushIfEnabled()** (11 connections) — `src/core/Bus.hpp`
- **.novaMemorySelect()** (11 connections) — `src/core/Bus.hpp`
- *... and 256 more nodes in this community*

## Relationships

- [Community 20](Community_20.md) (69 shared connections)
- [Community 800](Community_800.md) (40 shared connections)
- [Community 27](Community_27.md) (34 shared connections)
- [Community 71](Community_71.md) (17 shared connections)
- [Community 98](Community_98.md) (17 shared connections)
- [Community 359](Community_359.md) (15 shared connections)
- [Community 182](Community_182.md) (15 shared connections)
- [Community 10](Community_10.md) (15 shared connections)
- [Community 40](Community_40.md) (14 shared connections)
- [Community 81](Community_81.md) (13 shared connections)
- [Community 541](Community_541.md) (11 shared connections)
- [Community 412](Community_412.md) (10 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/FalconTrace.hpp`
- `src/core/MachineType.hpp`
- `src/core/PaintModel.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/Nova.hpp`

## Audit Trail

- EXTRACTED: 629 (58%)
- INFERRED: 462 (42%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*