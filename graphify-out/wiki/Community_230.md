# Community 230

> 151 nodes

## Key Concepts

- **.write16()** (65 connections) — `src/core/Bus.hpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.reset()** (56 connections) — `src/core/Machine.hpp`
- **.write32()** (55 connections) — `src/core/Bus.hpp`
- **.hardReset()** (55 connections) — `src/core/Machine.hpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.run()** (33 connections) — `src/core/Cpu68k.hpp`
- **Rig** (27 connections) — `tests/gemdos_process_logic.cpp`
- **.read16()** (27 connections) — `src/core/Bus.hpp`
- **testStateLost()** (25 connections) — `tests/state_lost_logic.cpp`
- **.saveState()** (21 connections) — `src/core/Machine.hpp`
- **Rig** (19 connections) — `tests/gemdos_snapshot_logic.cpp`
- **.setReg()** (19 connections) — `src/core/Cpu68k.hpp`
- **.loadState()** (19 connections) — `src/core/Machine.hpp`
- **.setSr()** (18 connections) — `src/core/Cpu68k.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **.read32()** (17 connections) — `src/core/Bus.hpp`
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (17 connections) — `tests/gemdos_process_logic.cpp`
- **.reg()** (16 connections) — `src/core/Cpu68k.hpp`
- **switchRom()** (16 connections) — `src/android/main_android.cpp`
- **Rig** (15 connections) — `tests/gemdos_dta_reuse_logic.cpp`
- **.handleOpcode()** (15 connections) — `src/io/GemdosHd.hpp`
- **testHostileStates()** (15 connections) — `tests/dsp56001_logic.cpp`
- *... and 126 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (65 shared connections)
- [Community 44](Community_44.md) (52 shared connections)
- [Community 10](Community_10.md) (45 shared connections)
- [Community 27](Community_27.md) (39 shared connections)
- [Community 172](Community_172.md) (18 shared connections)
- [Community 327](Community_327.md) (18 shared connections)
- [Community 37](Community_37.md) (17 shared connections)
- [Community 6](Community_6.md) (16 shared connections)
- [Community 175](Community_175.md) (15 shared connections)
- [Community 248](Community_248.md) (12 shared connections)
- [Community 380](Community_380.md) (12 shared connections)
- [Community 292](Community_292.md) (12 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/android/main_android.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/dsp56001_logic.cpp`
- `tests/falcon_scsi_logic.cpp`

## Audit Trail

- EXTRACTED: 292 (31%)
- INFERRED: 662 (69%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*