# Community 37

> 100 nodes

## Key Concepts

- **Bus.cpp** (140 connections) — `src/core/Bus.cpp`
- **.mmuTranslate()** (28 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16()** (9 connections) — `src/core/Bus.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Types de machine & mémoire** (9 connections) — `docs/IMPLEMENTED.md`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **2. Plan mémoire figé** (8 connections) — `docs/HYPOTHESES_ST.md`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- *... and 75 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (62 shared connections)
- [Community 423](Community_423.md) (50 shared connections)
- [Community 795](Community_795.md) (19 shared connections)
- [Community 27](Community_27.md) (18 shared connections)
- [Community 40](Community_40.md) (13 shared connections)
- [Community 117](Community_117.md) (11 shared connections)
- [Community 12](Community_12.md) (10 shared connections)
- [Community 13](Community_13.md) (10 shared connections)
- [Community 605](Community_605.md) (9 shared connections)
- [Community 6](Community_6.md) (9 shared connections)
- [Community 694](Community_694.md) (7 shared connections)
- [Community 71](Community_71.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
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
- `src/io/Fdc.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 285 (56%)
- INFERRED: 223 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*