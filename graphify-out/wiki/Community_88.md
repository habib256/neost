# Community 88

> 40 nodes

## Key Concepts

- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.heatNoteHostRange()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (9 connections) — `src/core/DmaSound.cpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.ramCycleRead16()** (8 connections) — `src/core/Bus.hpp`
- **Bus::runTtSccDma()** (8 connections) — `src/core/Bus.cpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **.ramSpaceRead8()** (7 connections) — `src/core/Bus.hpp`
- **.ramCycleRead8()** (7 connections) — `src/core/Bus.hpp`
- **mmuBank0Size()** (7 connections) — `src/core/Bus.cpp`
- **.videoRead16At()** (6 connections) — `src/core/Bus.hpp`
- **3. Les optimisations, et ce qu'elles paient** (6 connections) — `docs/PERFORMANCE.md`
- **.ramCycleRead16Slow()** (5 connections) — `src/core/Bus.hpp`
- **Performance du cœur : ~2,4× sur la même machine, à sortie octet-identique (2026-08-02)** (5 connections) — `CHANGELOG.md`
- *... and 15 more nodes in this community*

## Relationships

- [Community 504](Community_504.md) (24 shared connections)
- [Community 14](Community_14.md) (17 shared connections)
- [Community 460](Community_460.md) (16 shared connections)
- [Community 327](Community_327.md) (10 shared connections)
- [Community 230](Community_230.md) (8 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 12](Community_12.md) (6 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 9](Community_9.md) (4 shared connections)
- [Community 95](Community_95.md) (4 shared connections)
- [Community 20](Community_20.md) (3 shared connections)
- [Community 542](Community_542.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 87 (41%)
- INFERRED: 127 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*