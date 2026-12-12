# Community 230

> 101 nodes

## Key Concepts

- **.write16()** (62 connections) — `src/core/Bus.hpp`
- **.write32()** (50 connections) — `src/core/Bus.hpp`
- **.reset()** (47 connections) — `src/core/Machine.hpp`
- **.write8()** (45 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (17 connections) — `src/core/Cpu68k.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.reg()** (14 connections) — `src/core/Cpu68k.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **.MegaSteRig()** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.Rig()** (9 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **.cartRelaunch()** (9 connections) — `tests/gemdos_process_logic.cpp`
- **.Rig()** (8 connections) — `tests/gemdos_process_logic.cpp`
- **.trap()** (8 connections) — `tests/gemdos_directory_entries_logic.cpp`
- **.list()** (8 connections) — `tests/gemdos_directory_entries_logic.cpp`
- **testAciaOddByte()** (8 connections) — `tests/acia_odd_byte_logic.cpp`
- **.Rig()** (7 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.string()** (7 connections) — `tests/gemdos_snapshot_logic.cpp`
- *... and 76 more nodes in this community*

## Relationships

- [Community 18](Community_18.md) (34 shared connections)
- [Community 27](Community_27.md) (16 shared connections)
- [Community 487](Community_487.md) (12 shared connections)
- [Community 10](Community_10.md) (12 shared connections)
- [Community 71](Community_71.md) (11 shared connections)
- [Community 41](Community_41.md) (10 shared connections)
- [Community 430](Community_430.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 14](Community_14.md) (9 shared connections)
- [Community 467](Community_467.md) (7 shared connections)
- [Community 17](Community_17.md) (6 shared connections)
- [Community 677](Community_677.md) (5 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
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
- `tests/machine_fdc_media_vbl_logic.cpp`

## Audit Trail

- EXTRACTED: 162 (36%)
- INFERRED: 288 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*