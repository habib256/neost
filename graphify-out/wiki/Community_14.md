# Community 14

> 300 nodes

## Key Concepts

- **Bus** (331 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (133 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (46 connections) — `src/core/MachineType.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **.busFault()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (14 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (10 connections) — `src/core/Bus.hpp`
- *... and 275 more nodes in this community*

## Relationships

- [Community 189](Community_189.md) (62 shared connections)
- [Community 230](Community_230.md) (48 shared connections)
- [Community 245](Community_245.md) (39 shared connections)
- [Community 27](Community_27.md) (29 shared connections)
- [Community 169](Community_169.md) (15 shared connections)
- [Community 71](Community_71.md) (12 shared connections)
- [Community 141](Community_141.md) (12 shared connections)
- [Community 51](Community_51.md) (10 shared connections)
- [Community 327](Community_327.md) (10 shared connections)
- [Community 397](Community_397.md) (10 shared connections)
- [Community 13](Community_13.md) (9 shared connections)
- [Community 548](Community_548.md) (9 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/YM2149.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 635 (58%)
- INFERRED: 454 (42%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*