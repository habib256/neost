# Community 230

> 148 nodes

## Key Concepts

- **.write16()** (62 connections) — `src/core/Bus.hpp`
- **.write32()** (52 connections) — `src/core/Bus.hpp`
- **.write8()** (44 connections) — `src/core/Bus.hpp`
- **.read8()** (36 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.read16()** (23 connections) — `src/core/Bus.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (17 connections) — `src/core/Cpu68k.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.reg()** (14 connections) — `src/core/Cpu68k.hpp`
- **.setDirectory()** (14 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **PsgResetRig** (12 connections) — `tests/psg_reset_logic.cpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **Rig** (11 connections) — `tests/dmasound_microwire_timing_logic.cpp`
- **Rig** (11 connections) — `tests/gemdos_directory_entries_logic.cpp`
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- **testBusMmioMirror()** (11 connections) — `tests/bus_mmio_mirror_logic.cpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **testShifterStateGeometry()** (10 connections) — `tests/shifter_state_geometry_logic.cpp`
- *... and 123 more nodes in this community*

## Relationships

- [Community 644](Community_644.md) (33 shared connections)
- [Community 27](Community_27.md) (21 shared connections)
- [Community 452](Community_452.md) (13 shared connections)
- [Community 37](Community_37.md) (11 shared connections)
- [Community 39](Community_39.md) (11 shared connections)
- [Community 14](Community_14.md) (10 shared connections)
- [Community 142](Community_142.md) (10 shared connections)
- [Community 430](Community_430.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 10](Community_10.md) (8 shared connections)
- [Community 99](Community_99.md) (7 shared connections)
- [Community 47](Community_47.md) (7 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`
- `tests/psg_reset_logic.cpp`
- `tests/shifter_state_geometry_logic.cpp`

## Audit Trail

- EXTRACTED: 233 (43%)
- INFERRED: 315 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*