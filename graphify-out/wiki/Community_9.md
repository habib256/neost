# Community 9

> 161 nodes

## Key Concepts

- **.write16()** (67 connections) — `src/core/Bus.hpp`
- **.write32()** (53 connections) — `src/core/Bus.hpp`
- **.write8()** (48 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.read16()** (29 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (16 connections) — `tests/machine_timer_b_aer_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.read32()** (15 connections) — `src/core/Bus.hpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **PsgResetRig** (12 connections) — `tests/psg_reset_logic.cpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **Rig** (11 connections) — `tests/gemdos_directory_entries_logic.cpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- *... and 136 more nodes in this community*

## Relationships

- [Community 733](Community_733.md) (30 shared connections)
- [Community 24](Community_24.md) (20 shared connections)
- [Community 127](Community_127.md) (13 shared connections)
- [Community 14](Community_14.md) (13 shared connections)
- [Community 699](Community_699.md) (13 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 583](Community_583.md) (12 shared connections)
- [Community 71](Community_71.md) (11 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 206](Community_206.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 405](Community_405.md) (9 shared connections)

## Source Files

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
- `tests/machine_timer_b_aer_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`

## Audit Trail

- EXTRACTED: 255 (41%)
- INFERRED: 366 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*