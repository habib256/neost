# Community 230

> 102 nodes

## Key Concepts

- **.write16()** (65 connections) — `src/core/Bus.hpp`
- **.write32()** (55 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **.MegaSteRig()** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **Rig** (11 connections) — `tests/gemdos_directory_entries_logic.cpp`
- **machineHasBlitter()** (10 connections) — `src/core/MachineType.hpp`
- **.Rig()** (9 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **.cartRelaunch()** (9 connections) — `tests/gemdos_process_logic.cpp`
- **.Rig()** (8 connections) — `tests/gemdos_process_logic.cpp`
- **.trap()** (8 connections) — `tests/gemdos_directory_entries_logic.cpp`
- **.Rig()** (7 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.string()** (7 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.Rig()** (7 connections) — `tests/gemdos_names_logic.cpp`
- *... and 77 more nodes in this community*

## Relationships

- [Community 653](Community_653.md) (48 shared connections)
- [Community 27](Community_27.md) (18 shared connections)
- [Community 37](Community_37.md) (11 shared connections)
- [Community 23](Community_23.md) (9 shared connections)
- [Community 380](Community_380.md) (8 shared connections)
- [Community 430](Community_430.md) (7 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 17](Community_17.md) (6 shared connections)
- [Community 104](Community_104.md) (6 shared connections)
- [Community 136](Community_136.md) (4 shared connections)
- [Community 627](Community_627.md) (4 shared connections)
- [Community 400](Community_400.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/MachineType.hpp`
- `src/io/GemdosHd.hpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`

## Audit Trail

- EXTRACTED: 161 (40%)
- INFERRED: 238 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*