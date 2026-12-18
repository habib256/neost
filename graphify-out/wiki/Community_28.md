# Community 28

> 128 nodes

## Key Concepts

- **Bus.cpp** (138 connections) — `src/core/Bus.cpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write8()** (51 connections) — `src/core/Bus.hpp`
- **.read8()** (43 connections) — `src/core/Bus.hpp`
- **.read16()** (33 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (29 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (28 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (28 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.wide32()** (24 connections) — `src/core/Bus.hpp`
- **testBareBus()** (24 connections) — `tests/heatmap_logic.cpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.read32()** (20 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- *... and 103 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (122 shared connections)
- [Community 20](Community_20.md) (51 shared connections)
- [Community 592](Community_592.md) (41 shared connections)
- [Community 405](Community_405.md) (35 shared connections)
- [Community 27](Community_27.md) (20 shared connections)
- [Community 575](Community_575.md) (17 shared connections)
- [Community 10](Community_10.md) (15 shared connections)
- [Community 81](Community_81.md) (12 shared connections)
- [Community 18](Community_18.md) (11 shared connections)
- [Community 273](Community_273.md) (10 shared connections)
- [Community 605](Community_605.md) (9 shared connections)
- [Community 6](Community_6.md) (8 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Shifter.hpp`
- `src/io/Nova.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/heatmap_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`

## Audit Trail

- EXTRACTED: 362 (38%)
- INFERRED: 600 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*