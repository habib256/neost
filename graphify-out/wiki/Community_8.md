# Community 8

> 127 nodes

## Key Concepts

- **Bus.cpp** (133 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (45 connections) — `src/core/MachineType.hpp`
- **.write8()** (44 connections) — `src/core/Bus.hpp`
- **.read8()** (37 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **machineIsSte()** (26 connections) — `src/core/MachineType.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (24 connections) — `src/core/Bus.hpp`
- **.read16()** (24 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.wide32()** (19 connections) — `src/core/Bus.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.busFault()** (17 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaWrite8()** (15 connections) — `src/core/Bus.hpp`
- **.peek8()** (15 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (14 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (13 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (13 connections) — `src/core/Bus.hpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **.hostRamPtr()** (12 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- *... and 102 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (100 shared connections)
- [Community 230](Community_230.md) (42 shared connections)
- [Community 553](Community_553.md) (24 shared connections)
- [Community 87](Community_87.md) (21 shared connections)
- [Community 27](Community_27.md) (19 shared connections)
- [Community 442](Community_442.md) (15 shared connections)
- [Community 292](Community_292.md) (13 shared connections)
- [Community 321](Community_321.md) (12 shared connections)
- [Community 221](Community_221.md) (11 shared connections)
- [Community 138](Community_138.md) (11 shared connections)
- [Community 54](Community_54.md) (10 shared connections)
- [Community 13](Community_13.md) (10 shared connections)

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
- `src/core/DmaSound.cpp`
- `src/core/MachineType.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/gui/DebugWindows.cpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`

## Audit Trail

- EXTRACTED: 354 (40%)
- INFERRED: 528 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*