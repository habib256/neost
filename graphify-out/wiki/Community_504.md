# Community 504

> 110 nodes

## Key Concepts

- **Bus.cpp** (133 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (46 connections) — `src/core/MachineType.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (26 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **.busFault()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **drawSideWindows()** (17 connections) — `src/gui/AppLoop.cpp`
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
- *... and 85 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (91 shared connections)
- [Community 230](Community_230.md) (43 shared connections)
- [Community 460](Community_460.md) (22 shared connections)
- [Community 27](Community_27.md) (17 shared connections)
- [Community 327](Community_327.md) (12 shared connections)
- [Community 175](Community_175.md) (11 shared connections)
- [Community 397](Community_397.md) (11 shared connections)
- [Community 408](Community_408.md) (10 shared connections)
- [Community 102](Community_102.md) (9 shared connections)
- [Community 41](Community_41.md) (9 shared connections)
- [Community 10](Community_10.md) (8 shared connections)
- [Community 12](Community_12.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/MachineType.hpp`
- `src/gui/AppLoop.cpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Fdc.cpp`

## Audit Trail

- EXTRACTED: 315 (47%)
- INFERRED: 355 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*