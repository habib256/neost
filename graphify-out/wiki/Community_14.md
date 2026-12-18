# Community 14

> 294 nodes

## Key Concepts

- **Bus** (342 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (138 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (50 connections) — `src/core/MachineType.hpp`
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
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.loadTosImage()** (14 connections) — `src/core/Bus.hpp`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- *... and 269 more nodes in this community*

## Relationships

- [Community 20](Community_20.md) (50 shared connections)
- [Community 771](Community_771.md) (31 shared connections)
- [Community 27](Community_27.md) (28 shared connections)
- [Community 575](Community_575.md) (27 shared connections)
- [Community 592](Community_592.md) (25 shared connections)
- [Community 10](Community_10.md) (24 shared connections)
- [Community 207](Community_207.md) (21 shared connections)
- [Community 98](Community_98.md) (21 shared connections)
- [Community 735](Community_735.md) (16 shared connections)
- [Community 81](Community_81.md) (14 shared connections)
- [Community 314](Community_314.md) (13 shared connections)
- [Community 71](Community_71.md) (11 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/FalconTrace.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/PaintModel.hpp`
- `src/io/Dsp56001.hpp`
- `src/io/MidiAcia.hpp`
- `src/io/Nova.hpp`
- `src/io/TtRtc.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 638 (53%)
- INFERRED: 561 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*