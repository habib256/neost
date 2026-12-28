# Community 41

> 92 nodes

## Key Concepts

- **Bus.cpp** (140 connections) — `src/core/Bus.cpp`
- **.mmuTranslate()** (28 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.dmaWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.ttVideoMode()** (15 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16()** (9 connections) — `src/core/Bus.hpp`
- **Types de machine & mémoire** (9 connections) — `docs/IMPLEMENTED.md`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **.stPaletteWord()** (8 connections) — `src/core/Bus.hpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- **.ramSpaceRead8()** (7 connections) — `src/core/Bus.hpp`
- **.rdStePads()** (7 connections) — `src/core/Bus.hpp`
- *... and 67 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (64 shared connections)
- [Community 81](Community_81.md) (45 shared connections)
- [Community 349](Community_349.md) (10 shared connections)
- [Community 9](Community_9.md) (10 shared connections)
- [Community 27](Community_27.md) (10 shared connections)
- [Community 20](Community_20.md) (10 shared connections)
- [Community 899](Community_899.md) (10 shared connections)
- [Community 12](Community_12.md) (9 shared connections)
- [Community 206](Community_206.md) (9 shared connections)
- [Community 67](Community_67.md) (9 shared connections)
- [Community 182](Community_182.md) (8 shared connections)
- [Community 13](Community_13.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/MachineType.hpp`
- `src/io/TtRtc.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 267 (54%)
- INFERRED: 223 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*