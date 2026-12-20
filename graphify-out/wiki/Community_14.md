# Community 14

> 330 nodes

## Key Concepts

- **Bus** (358 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (140 connections) — `src/core/Bus.cpp`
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
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- *... and 305 more nodes in this community*

## Relationships

- [Community 20](Community_20.md) (65 shared connections)
- [Community 405](Community_405.md) (45 shared connections)
- [Community 764](Community_764.md) (41 shared connections)
- [Community 27](Community_27.md) (30 shared connections)
- [Community 49](Community_49.md) (28 shared connections)
- [Community 10](Community_10.md) (23 shared connections)
- [Community 98](Community_98.md) (23 shared connections)
- [Community 81](Community_81.md) (14 shared connections)
- [Community 292](Community_292.md) (13 shared connections)
- [Community 85](Community_85.md) (12 shared connections)
- [Community 18](Community_18.md) (12 shared connections)
- [Community 138](Community_138.md) (11 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/CartDevice.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/PaintModel.hpp`
- `src/io/FalconNvram.hpp`

## Audit Trail

- EXTRACTED: 686 (55%)
- INFERRED: 553 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*