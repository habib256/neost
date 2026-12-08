# Community 230

> 142 nodes

## Key Concepts

- **.write16()** (65 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.write32()** (55 connections) — `src/core/Bus.hpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.ok()** (32 connections) — `src/core/StateArchive.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.read16()** (27 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **testStateLost()** (25 connections) — `tests/state_lost_logic.cpp`
- **.saveState()** (21 connections) — `src/core/Machine.hpp`
- **netusbeeSelfTest()** (20 connections) — `src/headless/main_headless.cpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.loadState()** (19 connections) — `src/core/Machine.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.read32()** (17 connections) — `src/core/Bus.hpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **testHostileStates()** (15 connections) — `tests/dsp56001_logic.cpp`
- *... and 117 more nodes in this community*

## Relationships

- [Community 18](Community_18.md) (59 shared connections)
- [Community 14](Community_14.md) (55 shared connections)
- [Community 10](Community_10.md) (26 shared connections)
- [Community 118](Community_118.md) (24 shared connections)
- [Community 292](Community_292.md) (21 shared connections)
- [Community 447](Community_447.md) (18 shared connections)
- [Community 163](Community_163.md) (17 shared connections)
- [Community 460](Community_460.md) (16 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 380](Community_380.md) (12 shared connections)
- [Community 613](Community_613.md) (11 shared connections)
- [Community 111](Community_111.md) (10 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/StateArchive.hpp`
- `src/headless/main_headless.cpp`
- `src/io/GemdosHd.hpp`
- `src/io/Rtc.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/dsp56001_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_content_logic.cpp`
- `tests/gemdos_directory_entries_logic.cpp`
- `tests/gemdos_drive_mapping_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/gemdos_names_logic.cpp`
- `tests/gemdos_process_logic.cpp`

## Audit Trail

- EXTRACTED: 261 (32%)
- INFERRED: 543 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*