# Community 9

> 140 nodes

## Key Concepts

- **.write16()** (67 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write32()** (53 connections) — `src/core/Bus.hpp`
- **.reset()** (53 connections) — `src/core/Machine.hpp`
- **.write8()** (48 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.read16()** (29 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.normalizeAddress()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **testBareBus()** (24 connections) — `tests/heatmap_logic.cpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
- **.busFault()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- *... and 115 more nodes in this community*

## Relationships

- [Community 20](Community_20.md) (60 shared connections)
- [Community 87](Community_87.md) (50 shared connections)
- [Community 14](Community_14.md) (44 shared connections)
- [Community 27](Community_27.md) (23 shared connections)
- [Community 10](Community_10.md) (21 shared connections)
- [Community 699](Community_699.md) (16 shared connections)
- [Community 475](Community_475.md) (13 shared connections)
- [Community 71](Community_71.md) (13 shared connections)
- [Community 131](Community_131.md) (13 shared connections)
- [Community 187](Community_187.md) (12 shared connections)
- [Community 163](Community_163.md) (11 shared connections)
- [Community 141](Community_141.md) (10 shared connections)

## Source Files

- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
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
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`

## Audit Trail

- EXTRACTED: 283 (31%)
- INFERRED: 637 (69%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*