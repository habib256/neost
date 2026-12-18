# Community 20

> 146 nodes

## Key Concepts

- **.write16()** (70 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write32()** (56 connections) — `src/core/Bus.hpp`
- **.write8()** (49 connections) — `src/core/Bus.hpp`
- **.read8()** (40 connections) — `src/core/Bus.hpp`
- **.run()** (35 connections) — `src/core/Cpu68k.hpp`
- **.read16()** (30 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testBareBus()** (24 connections) — `tests/heatmap_logic.cpp`
- **.saveState()** (22 connections) — `src/core/Machine.hpp`
- **.loadState()** (21 connections) — `src/core/Machine.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setDirectory()** (19 connections) — `src/io/GemdosHd.hpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **.read32()** (18 connections) — `src/core/Bus.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **testDataCycle030()** (15 connections) — `tests/selftest_logic.cpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **testHuntFixes()** (14 connections) — `tests/heatmap_logic.cpp`
- *... and 121 more nodes in this community*

## Relationships

- [Community 290](Community_290.md) (48 shared connections)
- [Community 175](Community_175.md) (46 shared connections)
- [Community 27](Community_27.md) (37 shared connections)
- [Community 10](Community_10.md) (23 shared connections)
- [Community 14](Community_14.md) (21 shared connections)
- [Community 233](Community_233.md) (17 shared connections)
- [Community 405](Community_405.md) (17 shared connections)
- [Community 592](Community_592.md) (15 shared connections)
- [Community 71](Community_71.md) (14 shared connections)
- [Community 430](Community_430.md) (13 shared connections)
- [Community 757](Community_757.md) (12 shared connections)
- [Community 380](Community_380.md) (12 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/HeatMap.hpp`
- `src/core/Machine.hpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`

## Audit Trail

- EXTRACTED: 268 (33%)
- INFERRED: 548 (67%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*