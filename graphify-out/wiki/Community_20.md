# Community 20

> 92 nodes

## Key Concepts

- **Bus.cpp** (134 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (47 connections) — `src/core/MachineType.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.loadTosImage()** (14 connections) — `src/core/Bus.hpp`
- **.loadTos()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16()** (9 connections) — `src/core/Bus.hpp`
- **tosUnsupportedMachine()** (9 connections) — `src/core/MachineType.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Types de machine & mémoire** (9 connections) — `docs/IMPLEMENTED.md`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **2. Plan mémoire figé** (8 connections) — `docs/HYPOTHESES_ST.md`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.ramSpaceRead8()** (7 connections) — `src/core/Bus.hpp`
- *... and 67 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (62 shared connections)
- [Community 9](Community_9.md) (60 shared connections)
- [Community 131](Community_131.md) (23 shared connections)
- [Community 699](Community_699.md) (22 shared connections)
- [Community 127](Community_127.md) (18 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 12](Community_12.md) (12 shared connections)
- [Community 13](Community_13.md) (8 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 71](Community_71.md) (6 shared connections)
- [Community 187](Community_187.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/MachineType.hpp`
- `src/io/FalconNvram.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 263 (52%)
- INFERRED: 241 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*