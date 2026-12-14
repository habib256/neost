# Community 9

> 181 nodes

## Key Concepts

- **.write16()** (70 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write32()** (56 connections) — `src/core/Bus.hpp`
- **.write8()** (48 connections) — `src/core/Bus.hpp`
- **.read8()** (40 connections) — `src/core/Bus.hpp`
- **.run()** (33 connections) — `src/core/Cpu68k.hpp`
- **.read16()** (30 connections) — `src/core/Bus.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **testBareBus()** (24 connections) — `tests/heatmap_logic.cpp`
- **netusbeeSelfTest()** (20 connections) — `src/headless/main_headless.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **.read32()** (18 connections) — `src/core/Bus.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **Rig** (16 connections) — `tests/machine_timer_b_aer_logic.cpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- *... and 156 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (66 shared connections)
- [Community 24](Community_24.md) (63 shared connections)
- [Community 556](Community_556.md) (39 shared connections)
- [Community 27](Community_27.md) (31 shared connections)
- [Community 14](Community_14.md) (27 shared connections)
- [Community 405](Community_405.md) (22 shared connections)
- [Community 6](Community_6.md) (17 shared connections)
- [Community 292](Community_292.md) (13 shared connections)
- [Community 71](Community_71.md) (12 shared connections)
- [Community 505](Community_505.md) (11 shared connections)
- [Community 415](Community_415.md) (11 shared connections)
- [Community 430](Community_430.md) (10 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/MOIRA_WINUAE_CONVERGENCE.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_nvram_logic.cpp`

## Audit Trail

- EXTRACTED: 330 (35%)
- INFERRED: 619 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*