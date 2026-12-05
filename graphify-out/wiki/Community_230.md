# Community 230

> 131 nodes

## Key Concepts

- **.write16()** (65 connections) — `src/core/Bus.hpp`
- **.write32()** (55 connections) — `src/core/Bus.hpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (37 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.read16()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.setDirectory()** (16 connections) — `src/io/GemdosHd.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.reg()** (15 connections) — `src/core/Cpu68k.hpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **.MegaSteRig()** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **Rig** (11 connections) — `tests/gemdos_directory_entries_logic.cpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **cpuFastLimit()** (10 connections) — `src/core/Bus.hpp`
- *... and 106 more nodes in this community*

## Relationships

- [Community 41](Community_41.md) (43 shared connections)
- [Community 23](Community_23.md) (30 shared connections)
- [Community 27](Community_27.md) (14 shared connections)
- [Community 452](Community_452.md) (13 shared connections)
- [Community 14](Community_14.md) (12 shared connections)
- [Community 37](Community_37.md) (12 shared connections)
- [Community 116](Community_116.md) (10 shared connections)
- [Community 430](Community_430.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 508](Community_508.md) (8 shared connections)
- [Community 221](Community_221.md) (8 shared connections)
- [Community 142](Community_142.md) (7 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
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
- `tests/mmio_fidelity_logic.cpp`

## Audit Trail

- EXTRACTED: 220 (38%)
- INFERRED: 364 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*