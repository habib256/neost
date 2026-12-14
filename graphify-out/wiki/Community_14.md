# Community 14

> 286 nodes

## Key Concepts

- **Bus** (347 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (135 connections) — `src/core/Bus.cpp`
- **.videl()** (27 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Types de machine & mémoire** (9 connections) — `docs/IMPLEMENTED.md`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- *... and 261 more nodes in this community*

## Relationships

- [Community 556](Community_556.md) (95 shared connections)
- [Community 27](Community_27.md) (24 shared connections)
- [Community 757](Community_757.md) (21 shared connections)
- [Community 415](Community_415.md) (18 shared connections)
- [Community 405](Community_405.md) (15 shared connections)
- [Community 6](Community_6.md) (14 shared connections)
- [Community 10](Community_10.md) (13 shared connections)
- [Community 497](Community_497.md) (13 shared connections)
- [Community 696](Community_696.md) (13 shared connections)
- [Community 138](Community_138.md) (12 shared connections)
- [Community 48](Community_48.md) (11 shared connections)
- [Community 697](Community_697.md) (11 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/MachineType.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/io/FalconNvram.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 628 (67%)
- INFERRED: 314 (33%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*