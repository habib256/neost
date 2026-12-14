# Community 556

> 117 nodes

## Key Concepts

- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write8()** (49 connections) — `src/core/Bus.hpp`
- **.read8()** (40 connections) — `src/core/Bus.hpp`
- **.read16()** (30 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (29 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (27 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **testBareBus()** (24 connections) — `tests/heatmap_logic.cpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (21 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **.read32()** (18 connections) — `src/core/Bus.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.peekMapped8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (15 connections) — `src/core/Bus.hpp`
- **testHuntFixes()** (14 connections) — `tests/heatmap_logic.cpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- *... and 92 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (78 shared connections)
- [Community 405](Community_405.md) (52 shared connections)
- [Community 9](Community_9.md) (50 shared connections)
- [Community 696](Community_696.md) (25 shared connections)
- [Community 27](Community_27.md) (22 shared connections)
- [Community 415](Community_415.md) (19 shared connections)
- [Community 24](Community_24.md) (19 shared connections)
- [Community 10](Community_10.md) (17 shared connections)
- [Community 82](Community_82.md) (14 shared connections)
- [Community 221](Community_221.md) (14 shared connections)
- [Community 46](Community_46.md) (9 shared connections)
- [Community 81](Community_81.md) (9 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/HeatMap.hpp`
- `src/core/MachineType.hpp`
- `src/gui/DebugWindows.cpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/heatmap_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`

## Audit Trail

- EXTRACTED: 249 (30%)
- INFERRED: 579 (70%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*