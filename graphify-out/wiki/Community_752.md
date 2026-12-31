# Community 752

> 91 nodes

## Key Concepts

- **Bus.cpp** (142 connections) — `src/core/Bus.cpp`
- **.mmuTranslate()** (29 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (16 connections) — `src/core/Bus.hpp`
- **.addMfpWaitCycles()** (12 connections) — `src/core/Cpu68k.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.ramCycleRead16()** (11 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **.rdMfp()** (8 connections) — `src/core/Bus.hpp`
- **.rdStePads()** (8 connections) — `src/core/Bus.hpp`
- **mmuBank0Size()** (8 connections) — `src/core/Bus.cpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **3. 🔬 Fidélité au silicium, hors cœur — par puce** (8 connections) — `TODO.md`
- **.ramSpaceRead8()** (7 connections) — `src/core/Bus.hpp`
- **.videoRead16At()** (7 connections) — `src/core/Bus.hpp`
- **.ramCycleRead8()** (7 connections) — `src/core/Bus.hpp`
- **IoBlock** (6 connections) — `src/core/Bus.hpp`
- **.loadCart()** (6 connections) — `src/core/Bus.hpp`
- **.wrMfp()** (6 connections) — `src/core/Bus.hpp`
- *... and 66 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (50 shared connections)
- [Community 587](Community_587.md) (48 shared connections)
- [Community 899](Community_899.md) (20 shared connections)
- [Community 61](Community_61.md) (19 shared connections)
- [Community 666](Community_666.md) (15 shared connections)
- [Community 13](Community_13.md) (13 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 5](Community_5.md) (10 shared connections)
- [Community 20](Community_20.md) (7 shared connections)
- [Community 438](Community_438.md) (6 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 244](Community_244.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/ATARI_FORUM_MESURES.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/Shifter.hpp`
- `src/core/YM2149.hpp`
- `src/io/StePads.hpp`

## Audit Trail

- EXTRACTED: 265 (63%)
- INFERRED: 156 (37%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*