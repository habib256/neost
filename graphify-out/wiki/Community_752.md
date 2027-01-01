# Community 752

> 78 nodes

## Key Concepts

- **Bus.cpp** (142 connections) — `src/core/Bus.cpp`
- **.mmuTranslate()** (29 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.dmaWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.mmioRead8()** (14 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.ramCycleRead16()** (11 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- **Fdc::onFalconScsiEvent()** (10 connections) — `src/io/Fdc.cpp`
- **.vpaCycleWait()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **.rdStePads()** (8 connections) — `src/core/Bus.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **mmuBank0Size()** (8 connections) — `src/core/Bus.cpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.ramSpaceRead8()** (7 connections) — `src/core/Bus.hpp`
- *... and 53 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (60 shared connections)
- [Community 587](Community_587.md) (44 shared connections)
- [Community 899](Community_899.md) (23 shared connections)
- [Community 61](Community_61.md) (21 shared connections)
- [Community 12](Community_12.md) (18 shared connections)
- [Community 27](Community_27.md) (16 shared connections)
- [Community 802](Community_802.md) (11 shared connections)
- [Community 59](Community_59.md) (10 shared connections)
- [Community 20](Community_20.md) (9 shared connections)
- [Community 13](Community_13.md) (8 shared connections)
- [Community 158](Community_158.md) (6 shared connections)
- [Community 757](Community_757.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 254 (56%)
- INFERRED: 200 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*