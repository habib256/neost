# Community 9

> 129 nodes

## Key Concepts

- **.write16()** (66 connections) — `src/core/Bus.hpp`
- **.write32()** (53 connections) — `src/core/Bus.hpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.read16()** (28 connections) — `src/core/Bus.hpp`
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
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **testFalconBlitterCpu030()** (10 connections) — `tests/falcon_blitter_cpu030_logic.cpp`
- **testShifterStateGeometry()** (10 connections) — `tests/shifter_state_geometry_logic.cpp`
- *... and 104 more nodes in this community*

## Relationships

- [Community 20](Community_20.md) (38 shared connections)
- [Community 214](Community_214.md) (24 shared connections)
- [Community 14](Community_14.md) (15 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 430](Community_430.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 475](Community_475.md) (9 shared connections)
- [Community 71](Community_71.md) (9 shared connections)
- [Community 487](Community_487.md) (9 shared connections)
- [Community 573](Community_573.md) (8 shared connections)
- [Community 24](Community_24.md) (7 shared connections)
- [Community 292](Community_292.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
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

## Audit Trail

- EXTRACTED: 215 (38%)
- INFERRED: 352 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*