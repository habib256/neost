# Community 644

> 79 nodes

## Key Concepts

- **machineHas68030()** (43 connections) — `src/core/MachineType.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (24 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.busFault()** (17 connections) — `src/core/Bus.hpp`
- **.wide32()** (17 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaWrite8()** (15 connections) — `src/core/Bus.hpp`
- **.peek8()** (15 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (14 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (12 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (12 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (10 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **drawBitmapExplorer()** (10 connections) — `src/gui/DebugWindows.cpp`
- **.heatNoteHostRange()** (9 connections) — `src/core/Bus.hpp`
- *... and 54 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (56 shared connections)
- [Community 452](Community_452.md) (36 shared connections)
- [Community 230](Community_230.md) (27 shared connections)
- [Community 214](Community_214.md) (17 shared connections)
- [Community 27](Community_27.md) (16 shared connections)
- [Community 435](Community_435.md) (8 shared connections)
- [Community 67](Community_67.md) (8 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 234](Community_234.md) (6 shared connections)
- [Community 12](Community_12.md) (5 shared connections)
- [Community 221](Community_221.md) (5 shared connections)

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
- `src/core/MachineType.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 175 (36%)
- INFERRED: 311 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*