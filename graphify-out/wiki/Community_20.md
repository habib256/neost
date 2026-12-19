# Community 20

> 153 nodes

## Key Concepts

- **.write16()** (73 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write32()** (58 connections) — `src/core/Bus.hpp`
- **.write8()** (51 connections) — `src/core/Bus.hpp`
- **.read8()** (43 connections) — `src/core/Bus.hpp`
- **.run()** (36 connections) — `src/core/Cpu68k.hpp`
- **.read16()** (34 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.saveState()** (25 connections) — `src/core/Machine.hpp`
- **.reg()** (22 connections) — `src/core/Cpu68k.hpp`
- **.read32()** (21 connections) — `src/core/Bus.hpp`
- **.setReg()** (20 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (20 connections) — `src/core/Cpu68k.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setDirectory()** (19 connections) — `src/io/GemdosHd.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **busLevel()** (17 connections) — `tests/fastram_fastpath_logic.cpp`
- **.busFaultN()** (16 connections) — `src/core/Bus.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- *... and 128 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (69 shared connections)
- [Community 128](Community_128.md) (44 shared connections)
- [Community 27](Community_27.md) (35 shared connections)
- [Community 10](Community_10.md) (26 shared connections)
- [Community 405](Community_405.md) (17 shared connections)
- [Community 71](Community_71.md) (15 shared connections)
- [Community 605](Community_605.md) (15 shared connections)
- [Community 592](Community_592.md) (15 shared connections)
- [Community 541](Community_541.md) (12 shared connections)
- [Community 98](Community_98.md) (12 shared connections)
- [Community 113](Community_113.md) (11 shared connections)
- [Community 380](Community_380.md) (11 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Rtc.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/fastram_fastpath_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`

## Audit Trail

- EXTRACTED: 287 (32%)
- INFERRED: 610 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*