# Community 9

> 123 nodes

## Key Concepts

- **.write16()** (70 connections) — `src/core/Bus.hpp`
- **.write32()** (56 connections) — `src/core/Bus.hpp`
- **.write8()** (48 connections) — `src/core/Bus.hpp`
- **.read8()** (40 connections) — `src/core/Bus.hpp`
- **.read16()** (30 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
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
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **testFalconBlitterCpu030()** (10 connections) — `tests/falcon_blitter_cpu030_logic.cpp`
- *... and 98 more nodes in this community*

## Relationships

- [Community 24](Community_24.md) (47 shared connections)
- [Community 556](Community_556.md) (30 shared connections)
- [Community 27](Community_27.md) (16 shared connections)
- [Community 10](Community_10.md) (12 shared connections)
- [Community 14](Community_14.md) (11 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 167](Community_167.md) (10 shared connections)
- [Community 200](Community_200.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 405](Community_405.md) (9 shared connections)
- [Community 472](Community_472.md) (9 shared connections)
- [Community 292](Community_292.md) (9 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`

## Audit Trail

- EXTRACTED: 212 (35%)
- INFERRED: 390 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*