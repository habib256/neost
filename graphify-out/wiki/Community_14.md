# Community 14

> 271 nodes

## Key Concepts

- **Bus** (304 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (133 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (45 connections) — `src/core/MachineType.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (25 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.busFault()** (19 connections) — `src/core/Bus.hpp`
- **.wide32()** (19 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.peek8()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- *... and 246 more nodes in this community*

## Relationships

- [Community 153](Community_153.md) (41 shared connections)
- [Community 460](Community_460.md) (38 shared connections)
- [Community 230](Community_230.md) (36 shared connections)
- [Community 650](Community_650.md) (31 shared connections)
- [Community 27](Community_27.md) (24 shared connections)
- [Community 5](Community_5.md) (18 shared connections)
- [Community 70](Community_70.md) (15 shared connections)
- [Community 191](Community_191.md) (13 shared connections)
- [Community 141](Community_141.md) (12 shared connections)
- [Community 12](Community_12.md) (10 shared connections)
- [Community 37](Community_37.md) (9 shared connections)
- [Community 114](Community_114.md) (9 shared connections)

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
- `src/core/DmaSound.cpp`
- `src/core/MachineType.hpp`
- `src/core/Shifter.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/MidiAcia.hpp`
- `src/io/Scu.hpp`
- `src/io/TtScsi.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 596 (58%)
- INFERRED: 434 (42%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*