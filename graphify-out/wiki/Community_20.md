# Community 20

> 173 nodes

## Key Concepts

- **.write16()** (73 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write32()** (58 connections) — `src/core/Bus.hpp`
- **.write8()** (51 connections) — `src/core/Bus.hpp`
- **.read8()** (43 connections) — `src/core/Bus.hpp`
- **.run()** (36 connections) — `src/core/Cpu68k.hpp`
- **.read16()** (33 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.saveState()** (22 connections) — `src/core/Machine.hpp`
- **.loadState()** (21 connections) — `src/core/Machine.hpp`
- **.read32()** (20 connections) — `src/core/Bus.hpp`
- **.reg()** (20 connections) — `src/core/Cpu68k.hpp`
- **.call()** (20 connections) — `tests/gemdos_names_logic.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setDirectory()** (19 connections) — `src/io/GemdosHd.hpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **busLevel()** (17 connections) — `tests/fastram_fastpath_logic.cpp`
- **.busFaultN()** (16 connections) — `src/core/Bus.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- *... and 148 more nodes in this community*

## Relationships

- [Community 36](Community_36.md) (47 shared connections)
- [Community 27](Community_27.md) (40 shared connections)
- [Community 175](Community_175.md) (32 shared connections)
- [Community 592](Community_592.md) (26 shared connections)
- [Community 405](Community_405.md) (25 shared connections)
- [Community 10](Community_10.md) (22 shared connections)
- [Community 14](Community_14.md) (20 shared connections)
- [Community 380](Community_380.md) (19 shared connections)
- [Community 51](Community_51.md) (18 shared connections)
- [Community 71](Community_71.md) (15 shared connections)
- [Community 233](Community_233.md) (15 shared connections)
- [Community 430](Community_430.md) (13 shared connections)

## Source Files

- `docs/PERFORMANCE.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/fastram_fastpath_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`

## Audit Trail

- EXTRACTED: 327 (35%)
- INFERRED: 611 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*