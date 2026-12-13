# Community 9

> 137 nodes

## Key Concepts

- **.write16()** (67 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write32()** (53 connections) — `src/core/Bus.hpp`
- **.write8()** (48 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.run()** (31 connections) — `src/core/Cpu68k.hpp`
- **.read16()** (29 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testStateLost()** (25 connections) — `tests/state_lost_logic.cpp`
- **testBareBus()** (24 connections) — `tests/heatmap_logic.cpp`
- **.saveState()** (21 connections) — `src/core/Machine.hpp`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.read32()** (15 connections) — `src/core/Bus.hpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **testDataCycle030()** (15 connections) — `tests/selftest_logic.cpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- *... and 112 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (52 shared connections)
- [Community 87](Community_87.md) (42 shared connections)
- [Community 27](Community_27.md) (33 shared connections)
- [Community 10](Community_10.md) (24 shared connections)
- [Community 71](Community_71.md) (16 shared connections)
- [Community 292](Community_292.md) (16 shared connections)
- [Community 252](Community_252.md) (14 shared connections)
- [Community 594](Community_594.md) (13 shared connections)
- [Community 380](Community_380.md) (11 shared connections)
- [Community 430](Community_430.md) (10 shared connections)
- [Community 475](Community_475.md) (9 shared connections)
- [Community 557](Community_557.md) (9 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/StateArchive.hpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`
- `tests/heatmap_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`

## Audit Trail

- EXTRACTED: 251 (34%)
- INFERRED: 493 (66%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*