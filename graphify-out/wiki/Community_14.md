# Community 14

> 299 nodes

## Key Concepts

- **Bus** (344 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (140 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (53 connections) — `src/core/MachineType.hpp`
- **.peekMapped8()** (31 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (29 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (28 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.wide32()** (24 connections) — `src/core/Bus.hpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **testNova()** (23 connections) — `tests/nova_logic.cpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- *... and 274 more nodes in this community*

## Relationships

- [Community 27](Community_27.md) (39 shared connections)
- [Community 20](Community_20.md) (36 shared connections)
- [Community 85](Community_85.md) (32 shared connections)
- [Community 822](Community_822.md) (28 shared connections)
- [Community 49](Community_49.md) (27 shared connections)
- [Community 81](Community_81.md) (25 shared connections)
- [Community 98](Community_98.md) (20 shared connections)
- [Community 625](Community_625.md) (20 shared connections)
- [Community 875](Community_875.md) (14 shared connections)
- [Community 10](Community_10.md) (12 shared connections)
- [Community 12](Community_12.md) (12 shared connections)
- [Community 95](Community_95.md) (12 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/FalconTrace.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/PaintModel.hpp`
- `src/gui/MachineSummary.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/Nova.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 655 (55%)
- INFERRED: 544 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*