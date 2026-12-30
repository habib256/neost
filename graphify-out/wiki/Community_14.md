# Community 14

> 282 nodes

## Key Concepts

- **Bus** (352 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (142 connections) — `src/core/Bus.cpp`
- **.peekMapped8()** (31 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (30 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (29 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.wide32()** (24 connections) — `src/core/Bus.hpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (16 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.busFaultNSlow()** (14 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (14 connections) — `src/core/Bus.hpp`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.novaMemorySelect()** (11 connections) — `src/core/Bus.hpp`
- *... and 257 more nodes in this community*

## Relationships

- [Community 20](Community_20.md) (59 shared connections)
- [Community 27](Community_27.md) (36 shared connections)
- [Community 899](Community_899.md) (35 shared connections)
- [Community 418](Community_418.md) (34 shared connections)
- [Community 3](Community_3.md) (19 shared connections)
- [Community 98](Community_98.md) (16 shared connections)
- [Community 9](Community_9.md) (16 shared connections)
- [Community 182](Community_182.md) (15 shared connections)
- [Community 81](Community_81.md) (14 shared connections)
- [Community 5](Community_5.md) (14 shared connections)
- [Community 244](Community_244.md) (12 shared connections)
- [Community 438](Community_438.md) (11 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/FalconTrace.hpp`
- `src/core/MachineType.hpp`
- `src/io/Nova.hpp`
- `src/io/TtScsi.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 626 (56%)
- INFERRED: 484 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*