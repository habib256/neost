# Community 20

> 153 nodes

## Key Concepts

- **.write16()** (70 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write32()** (56 connections) — `src/core/Bus.hpp`
- **.write8()** (49 connections) — `src/core/Bus.hpp`
- **.read8()** (40 connections) — `src/core/Bus.hpp`
- **.run()** (35 connections) — `src/core/Cpu68k.hpp`
- **.read16()** (30 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.saveState()** (22 connections) — `src/core/Machine.hpp`
- **.loadState()** (21 connections) — `src/core/Machine.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.setDirectory()** (19 connections) — `src/io/GemdosHd.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **.read32()** (18 connections) — `src/core/Bus.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **Frontend & outillage** (18 connections) — `docs/IMPLEMENTED.md`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- *... and 128 more nodes in this community*

## Relationships

- [Community 290](Community_290.md) (60 shared connections)
- [Community 175](Community_175.md) (38 shared connections)
- [Community 10](Community_10.md) (34 shared connections)
- [Community 27](Community_27.md) (33 shared connections)
- [Community 405](Community_405.md) (20 shared connections)
- [Community 14](Community_14.md) (20 shared connections)
- [Community 233](Community_233.md) (13 shared connections)
- [Community 430](Community_430.md) (13 shared connections)
- [Community 678](Community_678.md) (12 shared connections)
- [Community 71](Community_71.md) (12 shared connections)
- [Community 380](Community_380.md) (12 shared connections)
- [Community 163](Community_163.md) (11 shared connections)

## Source Files

- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/io/CartridgeKey.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Rtc.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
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

## Audit Trail

- EXTRACTED: 285 (32%)
- INFERRED: 594 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*