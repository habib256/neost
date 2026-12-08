# Community 14

> 269 nodes

## Key Concepts

- **Bus** (304 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (133 connections) — `src/core/Bus.cpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.videl()** (21 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **cpuFastLimit()** (10 connections) — `src/core/Bus.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **.mmioSlotFor()** (8 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16()** (8 connections) — `src/core/Bus.hpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- *... and 244 more nodes in this community*

## Relationships

- [Community 230](Community_230.md) (80 shared connections)
- [Community 87](Community_87.md) (32 shared connections)
- [Community 460](Community_460.md) (31 shared connections)
- [Community 27](Community_27.md) (22 shared connections)
- [Community 153](Community_153.md) (17 shared connections)
- [Community 653](Community_653.md) (17 shared connections)
- [Community 184](Community_184.md) (10 shared connections)
- [Community 12](Community_12.md) (10 shared connections)
- [Community 296](Community_296.md) (9 shared connections)
- [Community 37](Community_37.md) (9 shared connections)
- [Community 13](Community_13.md) (9 shared connections)
- [Community 79](Community_79.md) (8 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Shifter.hpp`
- `src/core/YM2149.hpp`
- `src/io/MidiAcia.hpp`
- `src/io/Scu.hpp`
- `src/io/TtRtc.hpp`

## Audit Trail

- EXTRACTED: 564 (66%)
- INFERRED: 288 (34%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*