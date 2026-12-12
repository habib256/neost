# Community 214

> 92 nodes

## Key Concepts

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
- **.loadTosImage()** (14 connections) — `src/core/Bus.hpp`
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
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- *... and 67 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (97 shared connections)
- [Community 9](Community_9.md) (24 shared connections)
- [Community 20](Community_20.md) (15 shared connections)
- [Community 27](Community_27.md) (11 shared connections)
- [Community 86](Community_86.md) (11 shared connections)
- [Community 303](Community_303.md) (10 shared connections)
- [Community 558](Community_558.md) (10 shared connections)
- [Community 47](Community_47.md) (9 shared connections)
- [Community 141](Community_141.md) (7 shared connections)
- [Community 5](Community_5.md) (7 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 573](Community_573.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/MachineType.hpp`
- `src/core/TosChoice.cpp`
- `src/gui/DebugWindows.cpp`
- `src/gui/MachineSummary.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 196 (36%)
- INFERRED: 353 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*