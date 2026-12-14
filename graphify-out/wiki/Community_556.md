# Community 556

> 84 nodes

## Key Concepts

- **Bus.cpp** (135 connections) — `src/core/Bus.cpp`
- **.read8Slow()** (29 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (27 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (21 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.addressMask()** (10 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- **drawBitmapExplorer()** (10 connections) — `src/gui/DebugWindows.cpp`
- **.heatNoteHostRange()** (9 connections) — `src/core/Bus.hpp`
- *... and 59 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (85 shared connections)
- [Community 9](Community_9.md) (30 shared connections)
- [Community 226](Community_226.md) (22 shared connections)
- [Community 82](Community_82.md) (18 shared connections)
- [Community 24](Community_24.md) (14 shared connections)
- [Community 27](Community_27.md) (14 shared connections)
- [Community 757](Community_757.md) (13 shared connections)
- [Community 405](Community_405.md) (11 shared connections)
- [Community 81](Community_81.md) (8 shared connections)
- [Community 165](Community_165.md) (7 shared connections)
- [Community 412](Community_412.md) (7 shared connections)
- [Community 13](Community_13.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/gui/DebugWindows.cpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 277 (45%)
- INFERRED: 334 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*