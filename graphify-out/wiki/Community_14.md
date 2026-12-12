# Community 14

> 239 nodes

## Key Concepts

- **Bus** (331 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (9 connections) — `src/core/DmaSound.cpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16()** (8 connections) — `src/core/Bus.hpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MmuGlue** (7 connections) — `src/core/MmuGlue.hpp`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- **FalconMonitor** (7 connections) — `src/core/Bus.hpp`
- *... and 214 more nodes in this community*

## Relationships

- [Community 573](Community_573.md) (70 shared connections)
- [Community 9](Community_9.md) (69 shared connections)
- [Community 558](Community_558.md) (37 shared connections)
- [Community 19](Community_19.md) (14 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 88](Community_88.md) (12 shared connections)
- [Community 182](Community_182.md) (8 shared connections)
- [Community 46](Community_46.md) (8 shared connections)
- [Community 13](Community_13.md) (8 shared connections)
- [Community 79](Community_79.md) (7 shared connections)
- [Community 155](Community_155.md) (6 shared connections)
- [Community 6](Community_6.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/MmuGlue.hpp`
- `src/io/TtRtc.hpp`

## Audit Trail

- EXTRACTED: 483 (67%)
- INFERRED: 233 (33%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*