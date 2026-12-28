# Community 20

> 120 nodes

## Key Concepts

- **.write16()** (73 connections) — `src/core/Bus.hpp`
- **.write32()** (58 connections) — `src/core/Bus.hpp`
- **.write8()** (51 connections) — `src/core/Bus.hpp`
- **.read8()** (43 connections) — `src/core/Bus.hpp`
- **.read16()** (33 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **testNova()** (23 connections) — `tests/nova_logic.cpp`
- **.reg()** (22 connections) — `src/core/Cpu68k.hpp`
- **.setReg()** (21 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (21 connections) — `src/core/Cpu68k.hpp`
- **.read32()** (20 connections) — `src/core/Bus.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setDirectory()** (19 connections) — `src/io/GemdosHd.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **10. NeoST Workstation : la RAM rapide du 68040 (2026-12-18)** (13 connections) — `docs/PERFORMANCE.md`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- *... and 95 more nodes in this community*

## Relationships

- [Community 151](Community_151.md) (42 shared connections)
- [Community 756](Community_756.md) (39 shared connections)
- [Community 593](Community_593.md) (18 shared connections)
- [Community 14](Community_14.md) (17 shared connections)
- [Community 183](Community_183.md) (16 shared connections)
- [Community 27](Community_27.md) (14 shared connections)
- [Community 430](Community_430.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 221](Community_221.md) (9 shared connections)
- [Community 49](Community_49.md) (9 shared connections)
- [Community 292](Community_292.md) (9 shared connections)
- [Community 383](Community_383.md) (8 shared connections)

## Source Files

- `docs/PERFORMANCE.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dio_ste_logic.cpp`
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
- `tests/machine_fdc_media_vbl_logic.cpp`

## Audit Trail

- EXTRACTED: 217 (32%)
- INFERRED: 457 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*