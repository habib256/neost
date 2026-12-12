# Community 9

> 116 nodes

## Key Concepts

- **.write16()** (67 connections) — `src/core/Bus.hpp`
- **.write32()** (53 connections) — `src/core/Bus.hpp`
- **.write8()** (48 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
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
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **.MegaSteRig()** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **Rig** (11 connections) — `tests/gemdos_directory_entries_logic.cpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **.Rig()** (9 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **.cartRelaunch()** (9 connections) — `tests/gemdos_process_logic.cpp`
- **.Rig()** (8 connections) — `tests/gemdos_process_logic.cpp`
- *... and 91 more nodes in this community*

## Relationships

- [Community 87](Community_87.md) (44 shared connections)
- [Community 509](Community_509.md) (25 shared connections)
- [Community 27](Community_27.md) (16 shared connections)
- [Community 71](Community_71.md) (10 shared connections)
- [Community 430](Community_430.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 14](Community_14.md) (8 shared connections)
- [Community 206](Community_206.md) (8 shared connections)
- [Community 214](Community_214.md) (7 shared connections)
- [Community 17](Community_17.md) (6 shared connections)
- [Community 221](Community_221.md) (5 shared connections)
- [Community 10](Community_10.md) (5 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`
- `tests/psg_reset_logic.cpp`

## Audit Trail

- EXTRACTED: 184 (37%)
- INFERRED: 312 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*