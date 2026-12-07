# Community 230

> 125 nodes

## Key Concepts

- **.write16()** (65 connections) — `src/core/Bus.hpp`
- **.write32()** (55 connections) — `src/core/Bus.hpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (37 connections) — `src/core/Bus.hpp`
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
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **Rig** (11 connections) — `tests/gemdos_directory_entries_logic.cpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.Rig()** (9 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **.cartRelaunch()** (9 connections) — `tests/gemdos_process_logic.cpp`
- **testDmaSoundMmioState()** (9 connections) — `tests/dmasound_mmio_state_logic.cpp`
- *... and 100 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (40 shared connections)
- [Community 44](Community_44.md) (38 shared connections)
- [Community 27](Community_27.md) (17 shared connections)
- [Community 359](Community_359.md) (15 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 118](Community_118.md) (7 shared connections)
- [Community 37](Community_37.md) (6 shared connections)
- [Community 292](Community_292.md) (6 shared connections)
- [Community 17](Community_17.md) (6 shared connections)
- [Community 206](Community_206.md) (6 shared connections)
- [Community 34](Community_34.md) (5 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`

## Audit Trail

- EXTRACTED: 202 (39%)
- INFERRED: 310 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*