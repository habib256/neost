# Community 855

> 98 nodes

## Key Concepts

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
- **.busFaultN()** (17 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (16 connections) — `src/core/Bus.hpp`
- **Bus — écarts voulus (ne pas réaligner)** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.busFaultNSlow()** (14 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (14 connections) — `src/core/Bus.hpp`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (12 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.novaMemorySelect()** (11 connections) — `src/core/Bus.hpp`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **memConfigForBytes()** (11 connections) — `src/core/MachineType.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- *... and 73 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (94 shared connections)
- [Community 20](Community_20.md) (40 shared connections)
- [Community 899](Community_899.md) (18 shared connections)
- [Community 752](Community_752.md) (13 shared connections)
- [Community 98](Community_98.md) (13 shared connections)
- [Community 27](Community_27.md) (12 shared connections)
- [Community 12](Community_12.md) (12 shared connections)
- [Community 182](Community_182.md) (12 shared connections)
- [Community 81](Community_81.md) (11 shared connections)
- [Community 226](Community_226.md) (10 shared connections)
- [Community 763](Community_763.md) (10 shared connections)
- [Community 727](Community_727.md) (9 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `docs/archive/CHANGELOG_0.6.md`
- `docs/archive/PERFORMANCE_CAMPAGNE_CALLGRIND.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/MachineType.hpp`
- `src/io/Fdc.cpp`
- `src/io/Nova.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 302 (45%)
- INFERRED: 368 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*