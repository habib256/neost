# Community 20

> 105 nodes

## Key Concepts

- **.write16()** (73 connections) — `src/core/Bus.hpp`
- **.write32()** (58 connections) — `src/core/Bus.hpp`
- **.write8()** (51 connections) — `src/core/Bus.hpp`
- **.read8()** (43 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (22 connections) — `src/core/Cpu68k.hpp`
- **.setReg()** (20 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (20 connections) — `src/core/Cpu68k.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setDirectory()** (19 connections) — `src/io/GemdosHd.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **cpuFastLimit()** (10 connections) — `src/core/Bus.hpp`
- **testShifterStateGeometry()** (10 connections) — `tests/shifter_state_geometry_logic.cpp`
- **.Rig()** (9 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.trap()** (9 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **.cartRelaunch()** (9 connections) — `tests/gemdos_process_logic.cpp`
- **testDmaSoundMmioState()** (9 connections) — `tests/dmasound_mmio_state_logic.cpp`
- **.Rig()** (8 connections) — `tests/gemdos_process_logic.cpp`
- **.trap()** (8 connections) — `tests/gemdos_directory_entries_logic.cpp`
- *... and 80 more nodes in this community*

## Relationships

- [Community 85](Community_85.md) (43 shared connections)
- [Community 14](Community_14.md) (36 shared connections)
- [Community 593](Community_593.md) (14 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 483](Community_483.md) (11 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 17](Community_17.md) (8 shared connections)
- [Community 163](Community_163.md) (7 shared connections)
- [Community 54](Community_54.md) (6 shared connections)
- [Community 177](Community_177.md) (6 shared connections)
- [Community 221](Community_221.md) (6 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`
- `tests/gemdos_snapshot_logic.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/psg_reset_logic.cpp`
- `tests/shifter_state_geometry_logic.cpp`

## Audit Trail

- EXTRACTED: 188 (35%)
- INFERRED: 344 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*