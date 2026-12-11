# Community 41

> 127 nodes

## Key Concepts

- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **machineHas68030()** (46 connections) — `src/core/MachineType.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.read16()** (28 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **testBareBus()** (24 connections) — `tests/heatmap_logic.cpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
- **.busFault()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **drawSideWindows()** (17 connections) — `src/gui/AppLoop.cpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.read32()** (15 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (14 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- *... and 102 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (109 shared connections)
- [Community 230](Community_230.md) (50 shared connections)
- [Community 102](Community_102.md) (29 shared connections)
- [Community 10](Community_10.md) (20 shared connections)
- [Community 18](Community_18.md) (17 shared connections)
- [Community 27](Community_27.md) (16 shared connections)
- [Community 327](Community_327.md) (16 shared connections)
- [Community 94](Community_94.md) (13 shared connections)
- [Community 245](Community_245.md) (11 shared connections)
- [Community 141](Community_141.md) (11 shared connections)
- [Community 32](Community_32.md) (10 shared connections)
- [Community 461](Community_461.md) (10 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/CartDevice.hpp`
- `src/core/DmaSound.cpp`
- `src/core/MachineType.hpp`
- `src/gui/AppLoop.cpp`
- `src/gui/DebugWindows.cpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.cpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_scsi_logic.cpp`

## Audit Trail

- EXTRACTED: 273 (32%)
- INFERRED: 578 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*