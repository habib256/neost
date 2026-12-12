# Community 41

> 102 nodes

## Key Concepts

- **Bus.cpp** (132 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (46 connections) — `src/core/MachineType.hpp`
- **machineIsSte()** (27 connections) — `src/core/MachineType.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (25 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.busFault()** (18 connections) — `src/core/Bus.hpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaWrite8()** (15 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (14 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (14 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (10 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **drawBitmapExplorer()** (10 connections) — `src/gui/DebugWindows.cpp`
- **.heatNoteHostRange()** (9 connections) — `src/core/Bus.hpp`
- **.protectedBusCycle()** (9 connections) — `src/core/Bus.hpp`
- *... and 77 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (104 shared connections)
- [Community 230](Community_230.md) (34 shared connections)
- [Community 19](Community_19.md) (20 shared connections)
- [Community 557](Community_557.md) (18 shared connections)
- [Community 27](Community_27.md) (14 shared connections)
- [Community 325](Community_325.md) (10 shared connections)
- [Community 157](Community_157.md) (9 shared connections)
- [Community 12](Community_12.md) (8 shared connections)
- [Community 13](Community_13.md) (8 shared connections)
- [Community 466](Community_466.md) (8 shared connections)
- [Community 142](Community_142.md) (7 shared connections)
- [Community 169](Community_169.md) (6 shared connections)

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
- `src/core/MachinePresets.cpp`
- `src/core/MachineType.hpp`
- `src/core/Shifter.hpp`
- `src/core/TosChoice.cpp`
- `src/core/VideoGlue.cpp`
- `src/core/VideoGlue.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Fdc.cpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 301 (47%)
- INFERRED: 342 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*