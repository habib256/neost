# Community 509

> 103 nodes

## Key Concepts

- **Bus.cpp** (134 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (46 connections) — `src/core/MachineType.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **.busFault()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (14 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (10 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.addressMask()** (10 connections) — `src/core/Bus.hpp`
- **cpuFastLimit()** (10 connections) — `src/core/Bus.hpp`
- **machineHasBlitter()** (10 connections) — `src/core/MachineType.hpp`
- *... and 78 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (99 shared connections)
- [Community 9](Community_9.md) (28 shared connections)
- [Community 594](Community_594.md) (19 shared connections)
- [Community 87](Community_87.md) (18 shared connections)
- [Community 27](Community_27.md) (14 shared connections)
- [Community 127](Community_127.md) (14 shared connections)
- [Community 557](Community_557.md) (11 shared connections)
- [Community 635](Community_635.md) (9 shared connections)
- [Community 24](Community_24.md) (9 shared connections)
- [Community 12](Community_12.md) (8 shared connections)
- [Community 475](Community_475.md) (7 shared connections)
- [Community 141](Community_141.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/MachineType.hpp`
- `src/gui/DebugWindows.cpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 294 (47%)
- INFERRED: 336 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*