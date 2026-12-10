# Community 91

> 44 nodes

## Key Concepts

- **machineHas68030()** (46 connections) — `src/core/MachineType.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.addressMask()** (10 connections) — `src/core/Bus.hpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **drawBitmapExplorer()** (10 connections) — `src/gui/DebugWindows.cpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (9 connections) — `src/core/DmaSound.cpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Types de machine & mémoire** (9 connections) — `docs/IMPLEMENTED.md`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16()** (8 connections) — `src/core/Bus.hpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **2. Plan mémoire figé** (8 connections) — `docs/HYPOTHESES_ST.md`
- **.ramSpaceRead8()** (7 connections) — `src/core/Bus.hpp`
- **.ramCycleRead8()** (7 connections) — `src/core/Bus.hpp`
- **mmuBank0Size()** (7 connections) — `src/core/Bus.cpp`
- **.videoRead16At()** (6 connections) — `src/core/Bus.hpp`
- **Performance du cœur : ~2,4× sur la même machine, à sortie octet-identique (2026-08-02)** (6 connections) — `CHANGELOG.md`
- **.ramCycleRead16Slow()** (5 connections) — `src/core/Bus.hpp`
- *... and 19 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (43 shared connections)
- [Community 230](Community_230.md) (35 shared connections)
- [Community 447](Community_447.md) (12 shared connections)
- [Community 10](Community_10.md) (7 shared connections)
- [Community 12](Community_12.md) (7 shared connections)
- [Community 19](Community_19.md) (5 shared connections)
- [Community 123](Community_123.md) (5 shared connections)
- [Community 18](Community_18.md) (4 shared connections)
- [Community 88](Community_88.md) (4 shared connections)
- [Community 85](Community_85.md) (4 shared connections)
- [Community 550](Community_550.md) (4 shared connections)
- [Community 167](Community_167.md) (4 shared connections)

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

## Audit Trail

- EXTRACTED: 94 (34%)
- INFERRED: 181 (66%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*