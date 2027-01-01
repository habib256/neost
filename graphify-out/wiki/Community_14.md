# Community 14

> 287 nodes

## Key Concepts

- **Bus** (352 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (31 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (30 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (29 connections) — `src/core/Bus.hpp`
- **.wide32()** (27 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (17 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (16 connections) — `src/core/Bus.hpp`
- **Bus::peripheralReset()** (16 connections) — `src/core/Bus.cpp`
- **Bus — écarts voulus (ne pas réaligner)** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.busFaultNSlow()** (14 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (14 connections) — `src/core/Bus.hpp`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (12 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.novaMemorySelect()** (11 connections) — `src/core/Bus.hpp`
- *... and 262 more nodes in this community*

## Relationships

- [Community 899](Community_899.md) (82 shared connections)
- [Community 20](Community_20.md) (51 shared connections)
- [Community 61](Community_61.md) (35 shared connections)
- [Community 27](Community_27.md) (26 shared connections)
- [Community 98](Community_98.md) (20 shared connections)
- [Community 752](Community_752.md) (15 shared connections)
- [Community 59](Community_59.md) (13 shared connections)
- [Community 587](Community_587.md) (13 shared connections)
- [Community 676](Community_676.md) (12 shared connections)
- [Community 906](Community_906.md) (12 shared connections)
- [Community 81](Community_81.md) (12 shared connections)
- [Community 10](Community_10.md) (11 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `docs/archive/CHANGELOG_0.6.md`
- `docs/archive/CHANGELOG_0.7.md`
- `docs/archive/HYPOTHESES_ST_2026-11-10.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/CartDevice.hpp`
- `src/core/DmaSound.cpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.hpp`
- `src/io/Fdc.cpp`
- `src/io/TtScsi.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 573 (54%)
- INFERRED: 495 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*