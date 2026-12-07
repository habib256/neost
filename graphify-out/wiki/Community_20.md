# Community 20

> 60 nodes

## Key Concepts

- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (24 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.busFault()** (17 connections) — `src/core/Bus.hpp`
- **.wide32()** (17 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaWrite8()** (15 connections) — `src/core/Bus.hpp`
- **.peek8()** (15 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (14 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (12 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (12 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (10 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.heatNoteHostRange()** (9 connections) — `src/core/Bus.hpp`
- **.protectedBusCycle()** (9 connections) — `src/core/Bus.hpp`
- **.cartPortSelect()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (9 connections) — `src/core/DmaSound.cpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- *... and 35 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (46 shared connections)
- [Community 359](Community_359.md) (31 shared connections)
- [Community 402](Community_402.md) (23 shared connections)
- [Community 100](Community_100.md) (11 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 230](Community_230.md) (7 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 548](Community_548.md) (4 shared connections)
- [Community 113](Community_113.md) (4 shared connections)
- [Community 423](Community_423.md) (4 shared connections)
- [Community 540](Community_540.md) (4 shared connections)
- [Community 81](Community_81.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/io/Fdc.cpp`

## Audit Trail

- EXTRACTED: 134 (38%)
- INFERRED: 222 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*