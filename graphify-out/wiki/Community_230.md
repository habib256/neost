# Community 230

> 101 nodes

## Key Concepts

- **.write16()** (65 connections) — `src/core/Bus.hpp`
- **.write32()** (55 connections) — `src/core/Bus.hpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **machineHasBlitter()** (10 connections) — `src/core/MachineType.hpp`
- **testShifterStateGeometry()** (10 connections) — `tests/shifter_state_geometry_logic.cpp`
- **testTtCiin()** (10 connections) — `tests/tt_ciin_logic.cpp`
- **.Rig()** (9 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **.cartRelaunch()** (9 connections) — `tests/gemdos_process_logic.cpp`
- **testDmaSoundMmioState()** (9 connections) — `tests/dmasound_mmio_state_logic.cpp`
- **.Rig()** (8 connections) — `tests/gemdos_process_logic.cpp`
- **.trap()** (8 connections) — `tests/gemdos_directory_entries_logic.cpp`
- *... and 76 more nodes in this community*

## Relationships

- [Community 8](Community_8.md) (40 shared connections)
- [Community 653](Community_653.md) (22 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 10](Community_10.md) (10 shared connections)
- [Community 627](Community_627.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 14](Community_14.md) (8 shared connections)
- [Community 111](Community_111.md) (8 shared connections)
- [Community 37](Community_37.md) (6 shared connections)
- [Community 17](Community_17.md) (6 shared connections)
- [Community 293](Community_293.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/MachineType.hpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/psg_reset_logic.cpp`
- `tests/shifter_state_geometry_logic.cpp`

## Audit Trail

- EXTRACTED: 176 (36%)
- INFERRED: 313 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*