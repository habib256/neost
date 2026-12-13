# Community 733

> 70 nodes

## Key Concepts

- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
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
- *... and 45 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (52 shared connections)
- [Community 127](Community_127.md) (32 shared connections)
- [Community 9](Community_9.md) (30 shared connections)
- [Community 20](Community_20.md) (13 shared connections)
- [Community 27](Community_27.md) (12 shared connections)
- [Community 699](Community_699.md) (11 shared connections)
- [Community 32](Community_32.md) (7 shared connections)
- [Community 141](Community_141.md) (7 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 24](Community_24.md) (6 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 195](Community_195.md) (5 shared connections)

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
- `src/core/Shifter.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `tests/mmu_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 159 (35%)
- INFERRED: 294 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*