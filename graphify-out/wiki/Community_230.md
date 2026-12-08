# Community 230

> 151 nodes

## Key Concepts

- **.write16()** (65 connections) — `src/core/Bus.hpp`
- **.write32()** (55 connections) — `src/core/Bus.hpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (25 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (20 connections) — `src/core/Bus.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.busFault()** (19 connections) — `src/core/Bus.hpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.wide32()** (19 connections) — `src/core/Bus.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.peek8()** (15 connections) — `src/core/Bus.hpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (14 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **Rig** (13 connections) — `tests/gemdos_drive_mapping_logic.cpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (13 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (12 connections) — `src/core/Bus.hpp`
- *... and 126 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (80 shared connections)
- [Community 653](Community_653.md) (48 shared connections)
- [Community 27](Community_27.md) (29 shared connections)
- [Community 37](Community_37.md) (11 shared connections)
- [Community 87](Community_87.md) (10 shared connections)
- [Community 430](Community_430.md) (10 shared connections)
- [Community 380](Community_380.md) (10 shared connections)
- [Community 104](Community_104.md) (8 shared connections)
- [Community 460](Community_460.md) (7 shared connections)
- [Community 111](Community_111.md) (7 shared connections)
- [Community 141](Community_141.md) (6 shared connections)
- [Community 627](Community_627.md) (6 shared connections)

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
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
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

- EXTRACTED: 253 (35%)
- INFERRED: 472 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*