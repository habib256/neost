# Community 14

> 294 nodes

## Key Concepts

- **Bus** (352 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (142 connections) — `src/core/Bus.cpp`
- **.peekMapped8()** (31 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (30 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (29 connections) — `src/core/Bus.hpp`
- **.wide32()** (27 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (17 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (16 connections) — `src/core/Bus.hpp`
- **Bus — écarts voulus (ne pas réaligner)** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.busFaultNSlow()** (14 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (14 connections) — `src/core/Bus.hpp`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (12 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.novaMemorySelect()** (11 connections) — `src/core/Bus.hpp`
- *... and 269 more nodes in this community*

## Relationships

- [Community 20](Community_20.md) (73 shared connections)
- [Community 899](Community_899.md) (44 shared connections)
- [Community 27](Community_27.md) (36 shared connections)
- [Community 5](Community_5.md) (23 shared connections)
- [Community 182](Community_182.md) (19 shared connections)
- [Community 61](Community_61.md) (18 shared connections)
- [Community 787](Community_787.md) (17 shared connections)
- [Community 81](Community_81.md) (16 shared connections)
- [Community 98](Community_98.md) (16 shared connections)
- [Community 587](Community_587.md) (13 shared connections)
- [Community 12](Community_12.md) (11 shared connections)
- [Community 41](Community_41.md) (11 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `docs/archive/CHANGELOG_0.6.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/FalconTrace.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/PaintModel.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/Nova.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 647 (56%)
- INFERRED: 515 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*