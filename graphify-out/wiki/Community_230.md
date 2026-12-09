# Community 230

> 161 nodes

## Key Concepts

- **.write16()** (65 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write32()** (55 connections) — `src/core/Bus.hpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.read16()** (27 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (25 connections) — `src/core/Bus.hpp`
- **testStateLost()** (25 connections) — `tests/state_lost_logic.cpp`
- **.saveState()** (21 connections) — `src/core/Machine.hpp`
- **.read8Slow()** (20 connections) — `src/core/Bus.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.busFault()** (19 connections) — `src/core/Bus.hpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.loadState()** (19 connections) — `src/core/Machine.hpp`
- **.wide32()** (19 connections) — `src/core/Bus.hpp`
- **testFalcon040Profile()** (19 connections) — `tests/selftest_logic.cpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.read32()** (17 connections) — `src/core/Bus.hpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- *... and 136 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (84 shared connections)
- [Community 27](Community_27.md) (43 shared connections)
- [Community 118](Community_118.md) (38 shared connections)
- [Community 10](Community_10.md) (26 shared connections)
- [Community 447](Community_447.md) (19 shared connections)
- [Community 179](Community_179.md) (18 shared connections)
- [Community 701](Community_701.md) (16 shared connections)
- [Community 18](Community_18.md) (16 shared connections)
- [Community 460](Community_460.md) (16 shared connections)
- [Community 221](Community_221.md) (12 shared connections)
- [Community 380](Community_380.md) (12 shared connections)
- [Community 430](Community_430.md) (10 shared connections)

## Source Files

- `docs/HYPOTHESES_ST.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`

## Audit Trail

- EXTRACTED: 308 (33%)
- INFERRED: 639 (67%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*