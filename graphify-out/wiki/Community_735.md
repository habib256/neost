# Community 735

> 111 nodes

## Key Concepts

- **Bus.cpp** (138 connections) — `src/core/Bus.cpp`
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
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- *... and 86 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (70 shared connections)
- [Community 28](Community_28.md) (47 shared connections)
- [Community 27](Community_27.md) (19 shared connections)
- [Community 405](Community_405.md) (17 shared connections)
- [Community 592](Community_592.md) (12 shared connections)
- [Community 6](Community_6.md) (9 shared connections)
- [Community 575](Community_575.md) (9 shared connections)
- [Community 13](Community_13.md) (9 shared connections)
- [Community 555](Community_555.md) (7 shared connections)
- [Community 5](Community_5.md) (7 shared connections)
- [Community 206](Community_206.md) (6 shared connections)
- [Community 412](Community_412.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/io/Fdc.cpp`
- `src/io/MidiAcia.hpp`
- `src/io/TtRtc.hpp`

## Audit Trail

- EXTRACTED: 293 (56%)
- INFERRED: 226 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*