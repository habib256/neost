# Community 230

> 125 nodes

## Key Concepts

- **.write16()** (62 connections) — `src/core/Bus.hpp`
- **.write32()** (52 connections) — `src/core/Bus.hpp`
- **.write8()** (44 connections) — `src/core/Bus.hpp`
- **.read8()** (36 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **testStateLost()** (25 connections) — `tests/state_lost_logic.cpp`
- **.read16()** (23 connections) — `src/core/Bus.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.setSr()** (17 connections) — `src/core/Cpu68k.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.reg()** (14 connections) — `src/core/Cpu68k.hpp`
- **.setDirectory()** (14 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **testTtCback()** (13 connections) — `tests/tt_ciin_logic.cpp`
- **.read32()** (12 connections) — `src/core/Bus.hpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- *... and 100 more nodes in this community*

## Relationships

- [Community 644](Community_644.md) (33 shared connections)
- [Community 27](Community_27.md) (21 shared connections)
- [Community 14](Community_14.md) (14 shared connections)
- [Community 39](Community_39.md) (13 shared connections)
- [Community 10](Community_10.md) (11 shared connections)
- [Community 605](Community_605.md) (11 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 234](Community_234.md) (11 shared connections)
- [Community 142](Community_142.md) (11 shared connections)
- [Community 116](Community_116.md) (11 shared connections)
- [Community 223](Community_223.md) (10 shared connections)
- [Community 221](Community_221.md) (10 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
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

- EXTRACTED: 226 (37%)
- INFERRED: 382 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*