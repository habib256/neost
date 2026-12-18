# Community 175

> 81 nodes

## Key Concepts

- **machineHas68030()** (48 connections) — `src/core/MachineType.hpp`
- **.read8Slow()** (29 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (27 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (21 connections) — `src/core/Bus.hpp`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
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
- **cpuFastLimit()** (10 connections) — `src/core/Bus.hpp`
- **.heatNoteHostRange()** (9 connections) — `src/core/Bus.hpp`
- *... and 56 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (96 shared connections)
- [Community 20](Community_20.md) (46 shared connections)
- [Community 81](Community_81.md) (13 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 290](Community_290.md) (10 shared connections)
- [Community 51](Community_51.md) (9 shared connections)
- [Community 18](Community_18.md) (8 shared connections)
- [Community 54](Community_54.md) (7 shared connections)
- [Community 12](Community_12.md) (6 shared connections)
- [Community 125](Community_125.md) (6 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 371](Community_371.md) (6 shared connections)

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
- `src/core/MachineType.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Nova.hpp`
- `tests/mmu_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 175 (32%)
- INFERRED: 368 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*