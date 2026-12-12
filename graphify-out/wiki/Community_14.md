# Community 14

> 287 nodes

## Key Concepts

- **Bus** (319 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (134 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (46 connections) — `src/core/MachineType.hpp`
- **machineIsSte()** (27 connections) — `src/core/MachineType.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **.busFault()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (14 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- *... and 262 more nodes in this community*

## Relationships

- [Community 9](Community_9.md) (75 shared connections)
- [Community 594](Community_594.md) (49 shared connections)
- [Community 475](Community_475.md) (39 shared connections)
- [Community 27](Community_27.md) (29 shared connections)
- [Community 6](Community_6.md) (13 shared connections)
- [Community 609](Community_609.md) (12 shared connections)
- [Community 141](Community_141.md) (11 shared connections)
- [Community 54](Community_54.md) (10 shared connections)
- [Community 481](Community_481.md) (10 shared connections)
- [Community 13](Community_13.md) (10 shared connections)
- [Community 5](Community_5.md) (10 shared connections)
- [Community 71](Community_71.md) (9 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Crossbar.hpp`
- `src/core/FalconTrace.hpp`
- `src/core/MachinePresets.cpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.hpp`
- `src/core/TosChoice.cpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/MidiAcia.hpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 635 (55%)
- INFERRED: 513 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*