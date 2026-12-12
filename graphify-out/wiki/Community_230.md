# Community 230

> 129 nodes

## Key Concepts

- **.write16()** (62 connections) — `src/core/Bus.hpp`
- **.write32()** (50 connections) — `src/core/Bus.hpp`
- **.reset()** (47 connections) — `src/core/Machine.hpp`
- **.write8()** (44 connections) — `src/core/Bus.hpp`
- **.read8()** (37 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **testStateLost()** (25 connections) — `tests/state_lost_logic.cpp`
- **.read16()** (24 connections) — `src/core/Bus.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.setSr()** (17 connections) — `src/core/Cpu68k.hpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.reg()** (14 connections) — `src/core/Cpu68k.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- *... and 104 more nodes in this community*

## Relationships

- [Community 41](Community_41.md) (28 shared connections)
- [Community 18](Community_18.md) (24 shared connections)
- [Community 14](Community_14.md) (17 shared connections)
- [Community 10](Community_10.md) (17 shared connections)
- [Community 27](Community_27.md) (16 shared connections)
- [Community 475](Community_475.md) (14 shared connections)
- [Community 292](Community_292.md) (13 shared connections)
- [Community 32](Community_32.md) (12 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 163](Community_163.md) (10 shared connections)
- [Community 102](Community_102.md) (9 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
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

## Audit Trail

- EXTRACTED: 232 (35%)
- INFERRED: 426 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*