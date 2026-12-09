# Community 230

> 127 nodes

## Key Concepts

- **.write16()** (65 connections) — `src/core/Bus.hpp`
- **.write32()** (55 connections) — `src/core/Bus.hpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.read16()** (27 connections) — `src/core/Bus.hpp`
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
- **.MegaSteRig()** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **Rig** (11 connections) — `tests/gemdos_directory_entries_logic.cpp`
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **enecSelfTest()** (10 connections) — `src/headless/main_headless.cpp`
- *... and 102 more nodes in this community*

## Relationships

- [Community 118](Community_118.md) (32 shared connections)
- [Community 61](Community_61.md) (27 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 18](Community_18.md) (13 shared connections)
- [Community 460](Community_460.md) (11 shared connections)
- [Community 430](Community_430.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 14](Community_14.md) (9 shared connections)
- [Community 37](Community_37.md) (9 shared connections)
- [Community 653](Community_653.md) (8 shared connections)
- [Community 189](Community_189.md) (8 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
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
- `tests/mfp_mmio_decode_logic.cpp`

## Audit Trail

- EXTRACTED: 217 (38%)
- INFERRED: 360 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*