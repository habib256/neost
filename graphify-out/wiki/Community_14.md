# Community 14

> 328 nodes

## Key Concepts

- **Bus** (342 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (138 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (49 connections) — `src/core/MachineType.hpp`
- **Frontend & outillage** (34 connections) — `docs/IMPLEMENTED.md`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (29 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (28 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (28 connections) — `src/core/Bus.hpp`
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
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.ramAt()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- *... and 303 more nodes in this community*

## Relationships

- [Community 592](Community_592.md) (69 shared connections)
- [Community 51](Community_51.md) (44 shared connections)
- [Community 405](Community_405.md) (38 shared connections)
- [Community 27](Community_27.md) (32 shared connections)
- [Community 10](Community_10.md) (31 shared connections)
- [Community 541](Community_541.md) (21 shared connections)
- [Community 20](Community_20.md) (16 shared connections)
- [Community 81](Community_81.md) (15 shared connections)
- [Community 186](Community_186.md) (13 shared connections)
- [Community 820](Community_820.md) (12 shared connections)
- [Community 314](Community_314.md) (11 shared connections)
- [Community 46](Community_46.md) (10 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/FalconTrace.hpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/PaintModel.hpp`
- `src/gui/MachineSummary.hpp`
- `src/io/FalconNvram.hpp`

## Audit Trail

- EXTRACTED: 668 (54%)
- INFERRED: 580 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*