# Community 9

> 133 nodes

## Key Concepts

- **.write16()** (70 connections) — `src/core/Bus.hpp`
- **.write32()** (56 connections) — `src/core/Bus.hpp`
- **.write8()** (48 connections) — `src/core/Bus.hpp`
- **.read8()** (40 connections) — `src/core/Bus.hpp`
- **.read16()** (30 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **testBareBus()** (24 connections) — `tests/heatmap_logic.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **.read32()** (18 connections) — `src/core/Bus.hpp`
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
- **machineHasBlitter()** (11 connections) — `src/core/MachineType.hpp`
- *... and 108 more nodes in this community*

## Relationships

- [Community 49](Community_49.md) (42 shared connections)
- [Community 28](Community_28.md) (29 shared connections)
- [Community 472](Community_472.md) (25 shared connections)
- [Community 14](Community_14.md) (15 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 405](Community_405.md) (15 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 200](Community_200.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 750](Community_750.md) (8 shared connections)
- [Community 87](Community_87.md) (8 shared connections)
- [Community 633](Community_633.md) (7 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/MachineType.hpp`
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
- `tests/heatmap_logic.cpp`

## Audit Trail

- EXTRACTED: 230 (36%)
- INFERRED: 416 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*