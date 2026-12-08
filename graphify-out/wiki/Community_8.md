# Community 8

> 74 nodes

## Key Concepts

- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (25 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.busFault()** (19 connections) — `src/core/Bus.hpp`
- **.wide32()** (19 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.peek8()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (13 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (10 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **drawBitmapExplorer()** (10 connections) — `src/gui/DebugWindows.cpp`
- **.heatNoteHostRange()** (9 connections) — `src/core/Bus.hpp`
- **.protectedBusCycle()** (9 connections) — `src/core/Bus.hpp`
- **.addressMask()** (9 connections) — `src/core/Bus.hpp`
- **.cartPortSelect()** (9 connections) — `src/core/Bus.hpp`
- *... and 49 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (52 shared connections)
- [Community 442](Community_442.md) (30 shared connections)
- [Community 230](Community_230.md) (26 shared connections)
- [Community 87](Community_87.md) (18 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 653](Community_653.md) (11 shared connections)
- [Community 13](Community_13.md) (9 shared connections)
- [Community 141](Community_141.md) (7 shared connections)
- [Community 550](Community_550.md) (7 shared connections)
- [Community 44](Community_44.md) (6 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 627](Community_627.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/gui/DebugWindows.cpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 154 (35%)
- INFERRED: 283 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*