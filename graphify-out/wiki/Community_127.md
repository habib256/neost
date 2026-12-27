# Community 127

> 32 nodes

## Key Concepts

- **.mmuTranslate()** (28 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- **cpuFastLimit()** (10 connections) — `src/core/Bus.hpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16()** (9 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **2. Plan mémoire figé** (8 connections) — `docs/HYPOTHESES_ST.md`
- **.ramSpaceRead8()** (7 connections) — `src/core/Bus.hpp`
- **.ramCycleRead8()** (7 connections) — `src/core/Bus.hpp`
- **mmuBank0Size()** (7 connections) — `src/core/Bus.cpp`
- **.steVpaVoidWait()** (6 connections) — `src/core/Bus.hpp`
- **Performance du cœur : ~2,4× sur la même machine, à sortie octet-identique (2026-08-02)** (6 connections) — `CHANGELOG.md`
- **.ramCycleRead16Slow()** (5 connections) — `src/core/Bus.hpp`
- **.cpuFastLimitNow()** (4 connections) — `src/core/Bus.hpp`
- **.mmuConfNow()** (4 connections) — `src/core/Bus.hpp`
- **mmuFastLimit_** (4 connections) — `src/core/Bus.hpp`
- **.ramCycleWrite8()** (4 connections) — `src/core/Bus.hpp`
- **mmuConfSize()** (4 connections) — `src/core/Bus.cpp`
- *... and 7 more nodes in this community*

## Relationships

- [Community 756](Community_756.md) (21 shared connections)
- [Community 14](Community_14.md) (16 shared connections)
- [Community 183](Community_183.md) (14 shared connections)
- [Community 764](Community_764.md) (7 shared connections)
- [Community 20](Community_20.md) (7 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 848](Community_848.md) (5 shared connections)
- [Community 49](Community_49.md) (5 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 423](Community_423.md) (4 shared connections)
- [Community 594](Community_594.md) (3 shared connections)
- [Community 203](Community_203.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/MachineType.hpp`

## Audit Trail

- EXTRACTED: 72 (39%)
- INFERRED: 115 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*