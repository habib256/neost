# Community 9

> 125 nodes

## Key Concepts

- **.write16()** (67 connections) — `src/core/Bus.hpp`
- **.write32()** (53 connections) — `src/core/Bus.hpp`
- **.write8()** (48 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.read16()** (29 connections) — `src/core/Bus.hpp`
- **Shifter::glueSelfTest()** (28 connections) — `src/core/VideoGlue.cpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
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
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **testFalconBlitterCpu030()** (10 connections) — `tests/falcon_blitter_cpu030_logic.cpp`
- **testShifterStateGeometry()** (10 connections) — `tests/shifter_state_geometry_logic.cpp`
- *... and 100 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (34 shared connections)
- [Community 723](Community_723.md) (30 shared connections)
- [Community 27](Community_27.md) (14 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 71](Community_71.md) (10 shared connections)
- [Community 46](Community_46.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 87](Community_87.md) (10 shared connections)
- [Community 475](Community_475.md) (9 shared connections)
- [Community 206](Community_206.md) (8 shared connections)
- [Community 292](Community_292.md) (8 shared connections)
- [Community 127](Community_127.md) (7 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/VideoGlue.cpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`

## Audit Trail

- EXTRACTED: 223 (39%)
- INFERRED: 347 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*