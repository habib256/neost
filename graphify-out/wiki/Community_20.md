# Community 20

> 159 nodes

## Key Concepts

- **.write16()** (73 connections) — `src/core/Bus.hpp`
- **.write32()** (58 connections) — `src/core/Bus.hpp`
- **.write8()** (53 connections) — `src/core/Bus.hpp`
- **.read8()** (44 connections) — `src/core/Bus.hpp`
- **.read16()** (36 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testStateLost()** (25 connections) — `tests/state_lost_logic.cpp`
- **testNova()** (24 connections) — `tests/nova_logic.cpp`
- **.reg()** (23 connections) — `src/core/Cpu68k.hpp`
- **.setReg()** (21 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (21 connections) — `src/core/Cpu68k.hpp`
- **.read32()** (20 connections) — `src/core/Bus.hpp`
- **.setDirectory()** (20 connections) — `src/io/GemdosHd.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **busLevel()** (17 connections) — `tests/fastram_fastpath_logic.cpp`
- **.handleOpcode()** (16 connections) — `src/io/GemdosHd.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **RAM rapide du 68040 : charge, profils, preuves d'équivalence, gain, autres bancs et page web (2026-12-18)** (12 connections) — `docs/archive/PERFORMANCE_FASTRAM_68040_2026-12.md`
- *... and 134 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (51 shared connections)
- [Community 200](Community_200.md) (43 shared connections)
- [Community 899](Community_899.md) (21 shared connections)
- [Community 27](Community_27.md) (19 shared connections)
- [Community 556](Community_556.md) (17 shared connections)
- [Community 505](Community_505.md) (16 shared connections)
- [Community 221](Community_221.md) (12 shared connections)
- [Community 292](Community_292.md) (11 shared connections)
- [Community 430](Community_430.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 244](Community_244.md) (9 shared connections)
- [Community 264](Community_264.md) (9 shared connections)

## Source Files

- `docs/NOVA.md`
- `docs/PERFORMANCE.md`
- `docs/archive/PERFORMANCE_FASTRAM_68040_2026-12.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dio_ste_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/fastram_fastpath_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`

## Audit Trail

- EXTRACTED: 274 (37%)
- INFERRED: 475 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*