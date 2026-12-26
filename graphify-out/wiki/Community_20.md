# Community 20

> 196 nodes

## Key Concepts

- **.write16()** (73 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write32()** (58 connections) — `src/core/Bus.hpp`
- **.write8()** (51 connections) — `src/core/Bus.hpp`
- **.read8()** (43 connections) — `src/core/Bus.hpp`
- **.run()** (36 connections) — `src/core/Cpu68k.hpp`
- **.read16()** (33 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.saveState()** (25 connections) — `src/core/Machine.hpp`
- **testStateLost()** (25 connections) — `tests/state_lost_logic.cpp`
- **testNova()** (23 connections) — `tests/nova_logic.cpp`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
- **.read32()** (20 connections) — `src/core/Bus.hpp`
- **.setReg()** (20 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (20 connections) — `src/core/Cpu68k.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setDirectory()** (19 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **busLevel()** (17 connections) — `tests/fastram_fastpath_logic.cpp`
- **Rig** (16 connections) — `tests/machine_timer_b_aer_logic.cpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **testDataCycle030()** (15 connections) — `tests/selftest_logic.cpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- *... and 171 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (71 shared connections)
- [Community 10](Community_10.md) (52 shared connections)
- [Community 85](Community_85.md) (51 shared connections)
- [Community 27](Community_27.md) (39 shared connections)
- [Community 899](Community_899.md) (36 shared connections)
- [Community 71](Community_71.md) (29 shared connections)
- [Community 593](Community_593.md) (20 shared connections)
- [Community 98](Community_98.md) (19 shared connections)
- [Community 102](Community_102.md) (12 shared connections)
- [Community 483](Community_483.md) (10 shared connections)
- [Community 221](Community_221.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)

## Source Files

- `docs/PERFORMANCE.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.cpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`
- `src/io/Nova.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/fastram_fastpath_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`

## Audit Trail

- EXTRACTED: 344 (37%)
- INFERRED: 594 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*