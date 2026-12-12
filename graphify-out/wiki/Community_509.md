# Community 509

> 107 nodes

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
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (10 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.addressMask()** (10 connections) — `src/core/Bus.hpp`
- **machineHasBlitter()** (10 connections) — `src/core/MachineType.hpp`
- *... and 82 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (101 shared connections)
- [Community 9](Community_9.md) (25 shared connections)
- [Community 87](Community_87.md) (22 shared connections)
- [Community 127](Community_127.md) (20 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 594](Community_594.md) (14 shared connections)
- [Community 54](Community_54.md) (10 shared connections)
- [Community 635](Community_635.md) (9 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 141](Community_141.md) (7 shared connections)
- [Community 130](Community_130.md) (7 shared connections)
- [Community 221](Community_221.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/MachineType.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Fdc.cpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 310 (48%)
- INFERRED: 341 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*