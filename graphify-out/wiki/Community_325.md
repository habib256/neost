# Community 325

> 42 nodes

## Key Concepts

- **.mmuTranslate()** (29 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.mmioRead8()** (14 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **mmuBank0Size()** (8 connections) — `src/core/Bus.cpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **3. 🔬 Fidélité au silicium, hors cœur — par puce** (8 connections) — `TODO.md`
- **.ramSpaceRead8()** (7 connections) — `src/core/Bus.hpp`
- **.videoRead16At()** (7 connections) — `src/core/Bus.hpp`
- **.ramCycleRead8()** (7 connections) — `src/core/Bus.hpp`
- **Performance du cœur : ~2,4× sur la même machine, à sortie octet-identique (2026-08-02)** (6 connections) — `CHANGELOG.md`
- **.ramCycleRead16Slow()** (5 connections) — `src/core/Bus.hpp`
- **.ramCycleWrite8()** (5 connections) — `src/core/Bus.hpp`
- **.steCartRelocated()** (5 connections) — `src/core/Bus.hpp`
- **.hasGameCart()** (4 connections) — `src/core/Bus.hpp`
- **.steCartWindow()** (4 connections) — `src/core/Bus.hpp`
- **mmuConfSize()** (4 connections) — `src/core/Bus.cpp`
- **mmuXlatSTE()** (4 connections) — `src/core/Bus.cpp`
- **mmuXlatSTF()** (4 connections) — `src/core/Bus.cpp`
- *... and 17 more nodes in this community*

## Relationships

- [Community 587](Community_587.md) (19 shared connections)
- [Community 752](Community_752.md) (17 shared connections)
- [Community 14](Community_14.md) (14 shared connections)
- [Community 61](Community_61.md) (13 shared connections)
- [Community 13](Community_13.md) (8 shared connections)
- [Community 438](Community_438.md) (7 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 59](Community_59.md) (4 shared connections)
- [Community 24](Community_24.md) (4 shared connections)
- [Community 20](Community_20.md) (4 shared connections)
- [Community 106](Community_106.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/ATARI_FORUM_MESURES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/Shifter.hpp`
- `src/io/StePads.hpp`

## Audit Trail

- EXTRACTED: 81 (45%)
- INFERRED: 101 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*