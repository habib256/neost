# Community 371

> 73 nodes

## Key Concepts

- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **.busFault()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (14 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (10 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.addressMask()** (10 connections) — `src/core/Bus.hpp`
- **drawBitmapExplorer()** (10 connections) — `src/gui/DebugWindows.cpp`
- **.heatNoteHostRange()** (9 connections) — `src/core/Bus.hpp`
- **.protectedBusCycle()** (9 connections) — `src/core/Bus.hpp`
- **.cartPortSelect()** (9 connections) — `src/core/Bus.hpp`
- *... and 48 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (85 shared connections)
- [Community 9](Community_9.md) (25 shared connections)
- [Community 594](Community_594.md) (16 shared connections)
- [Community 27](Community_27.md) (10 shared connections)
- [Community 402](Community_402.md) (8 shared connections)
- [Community 54](Community_54.md) (8 shared connections)
- [Community 12](Community_12.md) (8 shared connections)
- [Community 141](Community_141.md) (7 shared connections)
- [Community 13](Community_13.md) (6 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 214](Community_214.md) (5 shared connections)
- [Community 127](Community_127.md) (4 shared connections)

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
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 159 (36%)
- INFERRED: 282 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*