# Community 14

> 330 nodes

## Key Concepts

- **Bus** (344 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (140 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (52 connections) — `src/core/MachineType.hpp`
- **.peekMapped8()** (31 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (29 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (28 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.wide32()** (24 connections) — `src/core/Bus.hpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (16 connections) — `src/core/Bus.hpp`
- **Bus::peripheralReset()** (16 connections) — `src/core/Bus.cpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- *... and 305 more nodes in this community*

## Relationships

- [Community 20](Community_20.md) (71 shared connections)
- [Community 27](Community_27.md) (54 shared connections)
- [Community 71](Community_71.md) (43 shared connections)
- [Community 899](Community_899.md) (41 shared connections)
- [Community 49](Community_49.md) (31 shared connections)
- [Community 98](Community_98.md) (27 shared connections)
- [Community 102](Community_102.md) (22 shared connections)
- [Community 182](Community_182.md) (22 shared connections)
- [Community 5](Community_5.md) (21 shared connections)
- [Community 10](Community_10.md) (13 shared connections)
- [Community 13](Community_13.md) (11 shared connections)
- [Community 292](Community_292.md) (10 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/CartDevice.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/DmaSound.cpp`
- `src/core/FalconTrace.hpp`
- `src/core/MachineType.hpp`
- `src/core/PaintModel.hpp`
- `src/core/Shifter.hpp`
- `src/gui/MachineSummary.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/Scu.hpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 679 (54%)
- INFERRED: 584 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*