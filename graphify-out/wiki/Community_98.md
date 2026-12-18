# Community 98

> 34 nodes

## Key Concepts

- **.mmuTranslate()** (28 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16()** (9 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **.ramSpaceRead8()** (7 connections) — `src/core/Bus.hpp`
- **.ramCycleRead8()** (7 connections) — `src/core/Bus.hpp`
- **mmuBank0Size()** (7 connections) — `src/core/Bus.cpp`
- **.videoRead16At()** (6 connections) — `src/core/Bus.hpp`
- **Performance du cœur : ~2,4× sur la même machine, à sortie octet-identique (2026-08-02)** (6 connections) — `CHANGELOG.md`
- **HeatPause** (5 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16Slow()** (5 connections) — `src/core/Bus.hpp`
- **.heatSink()** (5 connections) — `src/core/Bus.hpp`
- **.ramCycleWrite8()** (4 connections) — `src/core/Bus.hpp`
- **mmuConfSize()** (4 connections) — `src/core/Bus.cpp`
- **mmuXlatSTE()** (4 connections) — `src/core/Bus.cpp`
- **mmuXlatSTF()** (4 connections) — `src/core/Bus.cpp`
- **Pilotage externe déterministe de NeoST (2026-09-04)** (3 connections) — `CHANGELOG.md`
- **Refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 9 more nodes in this community*

## Relationships

- [Community 175](Community_175.md) (19 shared connections)
- [Community 14](Community_14.md) (15 shared connections)
- [Community 406](Community_406.md) (14 shared connections)
- [Community 51](Community_51.md) (10 shared connections)
- [Community 314](Community_314.md) (7 shared connections)
- [Community 20](Community_20.md) (7 shared connections)
- [Community 13](Community_13.md) (6 shared connections)
- [Community 46](Community_46.md) (4 shared connections)
- [Community 120](Community_120.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 354](Community_354.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`

## Audit Trail

- EXTRACTED: 67 (41%)
- INFERRED: 95 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*