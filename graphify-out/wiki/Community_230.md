# Community 230

> 138 nodes

## Key Concepts

- **.write16()** (66 connections) — `src/core/Bus.hpp`
- **.write32()** (55 connections) — `src/core/Bus.hpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (39 connections) — `src/core/Bus.hpp`
- **.read16()** (28 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (25 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (20 connections) — `src/core/Bus.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.busFault()** (19 connections) — `src/core/Bus.hpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.wide32()** (19 connections) — `src/core/Bus.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.peek8()** (15 connections) — `src/core/Bus.hpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (13 connections) — `src/core/Bus.hpp`
- *... and 113 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (57 shared connections)
- [Community 18](Community_18.md) (52 shared connections)
- [Community 91](Community_91.md) (35 shared connections)
- [Community 27](Community_27.md) (20 shared connections)
- [Community 111](Community_111.md) (12 shared connections)
- [Community 37](Community_37.md) (11 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 100](Community_100.md) (8 shared connections)
- [Community 221](Community_221.md) (8 shared connections)
- [Community 88](Community_88.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/gui/DebugWindows.cpp`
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

## Audit Trail

- EXTRACTED: 253 (34%)
- INFERRED: 494 (66%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*