# Community 20

> 173 nodes

## Key Concepts

- **.write16()** (73 connections) — `src/core/Bus.hpp`
- **.write32()** (58 connections) — `src/core/Bus.hpp`
- **.write8()** (53 connections) — `src/core/Bus.hpp`
- **.read8()** (44 connections) — `src/core/Bus.hpp`
- **.read16()** (33 connections) — `src/core/Bus.hpp`
- **Shifter::glueSelfTest()** (33 connections) — `src/core/VideoGlue.cpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.reg()** (23 connections) — `src/core/Cpu68k.hpp`
- **testNova()** (23 connections) — `tests/nova_logic.cpp`
- **.setReg()** (21 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (21 connections) — `src/core/Cpu68k.hpp`
- **.read32()** (20 connections) — `src/core/Bus.hpp`
- **.setDirectory()** (20 connections) — `src/io/GemdosHd.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **busLevel()** (17 connections) — `tests/fastram_fastpath_logic.cpp`
- **.busFaultN()** (16 connections) — `src/core/Bus.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.renderLine()** (15 connections) — `src/core/Shifter.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **Machine::finalizeFrame_()** (14 connections) — `src/core/Machine.cpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- *... and 148 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (63 shared connections)
- [Community 9](Community_9.md) (48 shared connections)
- [Community 593](Community_593.md) (24 shared connections)
- [Community 27](Community_27.md) (24 shared connections)
- [Community 5](Community_5.md) (22 shared connections)
- [Community 292](Community_292.md) (14 shared connections)
- [Community 244](Community_244.md) (13 shared connections)
- [Community 10](Community_10.md) (12 shared connections)
- [Community 899](Community_899.md) (11 shared connections)
- [Community 67](Community_67.md) (11 shared connections)
- [Community 221](Community_221.md) (11 shared connections)
- [Community 264](Community_264.md) (10 shared connections)

## Source Files

- `docs/PERFORMANCE.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dio_ste_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/fastram_fastpath_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`

## Audit Trail

- EXTRACTED: 336 (39%)
- INFERRED: 518 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*