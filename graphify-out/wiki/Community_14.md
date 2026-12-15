# Community 14

> 328 nodes

## Key Concepts

- **Bus** (347 connections) — `src/core/Bus.hpp`
- **machineHas68030()** (47 connections) — `src/core/MachineType.hpp`
- **.read8Slow()** (29 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (27 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **testBareBus()** (24 connections) — `tests/heatmap_logic.cpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (21 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **Performance du cœur NeoST — profil, optimisations, recette de build** (12 connections) — `docs/PERFORMANCE.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- *... and 303 more nodes in this community*

## Relationships

- [Community 175](Community_175.md) (65 shared connections)
- [Community 319](Community_319.md) (62 shared connections)
- [Community 541](Community_541.md) (52 shared connections)
- [Community 723](Community_723.md) (28 shared connections)
- [Community 27](Community_27.md) (25 shared connections)
- [Community 10](Community_10.md) (20 shared connections)
- [Community 474](Community_474.md) (14 shared connections)
- [Community 9](Community_9.md) (14 shared connections)
- [Community 46](Community_46.md) (12 shared connections)
- [Community 165](Community_165.md) (11 shared connections)
- [Community 76](Community_76.md) (11 shared connections)
- [Community 18](Community_18.md) (11 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/CartDevice.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/HeatMap.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/TtRtc.hpp`

## Audit Trail

- EXTRACTED: 635 (54%)
- INFERRED: 537 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*