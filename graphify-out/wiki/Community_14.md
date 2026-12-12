# Community 14

> 274 nodes

## Key Concepts

- **Bus** (333 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (134 connections) — `src/core/Bus.cpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.videl()** (26 connections) — `src/core/Bus.hpp`
- **.write8()** (19 connections) — `src/core/Shifter.hpp`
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
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.rdDsp()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (9 connections) — `src/core/DmaSound.cpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- *... and 249 more nodes in this community*

## Relationships

- [Community 509](Community_509.md) (94 shared connections)
- [Community 10](Community_10.md) (40 shared connections)
- [Community 127](Community_127.md) (38 shared connections)
- [Community 27](Community_27.md) (25 shared connections)
- [Community 195](Community_195.md) (15 shared connections)
- [Community 419](Community_419.md) (12 shared connections)
- [Community 87](Community_87.md) (10 shared connections)
- [Community 594](Community_594.md) (8 shared connections)
- [Community 242](Community_242.md) (8 shared connections)
- [Community 5](Community_5.md) (8 shared connections)
- [Community 402](Community_402.md) (7 shared connections)
- [Community 214](Community_214.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/FalconTrace.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.hpp`
- `src/core/YM2149.hpp`
- `src/io/Dsp56001.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 595 (64%)
- INFERRED: 334 (36%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*