# Community 9

> 180 nodes

## Key Concepts

- **.write16()** (66 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write32()** (53 connections) — `src/core/Bus.hpp`
- **.write8()** (48 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.read16()** (28 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.normalizeAddress()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
- **.busFault()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.read32()** (15 connections) — `src/core/Bus.hpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **.falconFastRam()** (15 connections) — `src/core/Bus.hpp`
- *... and 155 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (108 shared connections)
- [Community 24](Community_24.md) (42 shared connections)
- [Community 27](Community_27.md) (31 shared connections)
- [Community 79](Community_79.md) (29 shared connections)
- [Community 415](Community_415.md) (28 shared connections)
- [Community 10](Community_10.md) (19 shared connections)
- [Community 71](Community_71.md) (14 shared connections)
- [Community 200](Community_200.md) (13 shared connections)
- [Community 405](Community_405.md) (13 shared connections)
- [Community 221](Community_221.md) (11 shared connections)
- [Community 430](Community_430.md) (11 shared connections)
- [Community 573](Community_573.md) (10 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HYPOTHESES_ST.md`
- `docs/PERFORMANCE.md`
- `docs/archive/ETUDE_ACCELERATEURS_FALCON_040_060.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/gui/DebugWindows.cpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`

## Audit Trail

- EXTRACTED: 327 (34%)
- INFERRED: 644 (66%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*