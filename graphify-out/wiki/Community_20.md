# Community 20

> 127 nodes

## Key Concepts

- **.write16()** (73 connections) — `src/core/Bus.hpp`
- **.write32()** (58 connections) — `src/core/Bus.hpp`
- **.write8()** (51 connections) — `src/core/Bus.hpp`
- **.read8()** (43 connections) — `src/core/Bus.hpp`
- **.read16()** (33 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (22 connections) — `src/core/Cpu68k.hpp`
- **.setReg()** (21 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (21 connections) — `src/core/Cpu68k.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setDirectory()** (19 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **10. NeoST Workstation : la RAM rapide du 68040 (2026-12-18)** (13 connections) — `docs/PERFORMANCE.md`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **enecSelfTest()** (10 connections) — `src/headless/main_headless.cpp`
- **testFalconBlitterCpu030()** (10 connections) — `tests/falcon_blitter_cpu030_logic.cpp`
- **testShifterStateGeometry()** (10 connections) — `tests/shifter_state_geometry_logic.cpp`
- *... and 102 more nodes in this community*

## Relationships

- [Community 9](Community_9.md) (36 shared connections)
- [Community 81](Community_81.md) (28 shared connections)
- [Community 27](Community_27.md) (16 shared connections)
- [Community 899](Community_899.md) (12 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 41](Community_41.md) (10 shared connections)
- [Community 14](Community_14.md) (10 shared connections)
- [Community 593](Community_593.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 464](Community_464.md) (9 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 244](Community_244.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`

## Audit Trail

- EXTRACTED: 227 (36%)
- INFERRED: 399 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*