# Community 23

> 91 nodes

## Key Concepts

- **.setCallback()** (95 connections) — `src/core/Scheduler.hpp`
- **.write8()** (73 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (65 connections) — `src/core/Scheduler.hpp`
- **.reset()** (40 connections) — `src/io/Fdc.hpp`
- **.reset()** (34 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (27 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.write8()** (23 connections) — `src/io/Ikbd.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.setScheduler()** (23 connections) — `src/io/Mfp.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **.setScheduler()** (16 connections) — `src/io/Ikbd.hpp`
- **testMfpClock()** (15 connections) — `tests/mfp_clock_logic.cpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **.setSoundSink()** (14 connections) — `src/io/Fdc.hpp`
- **.MegaSteRig()** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.FdcRig()** (12 connections) — `tests/fuzz_diskimage.cpp`
- **.Rig()** (12 connections) — `tests/fdc_live_media_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_media_change_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_selection_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_deleted_track_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_sector_rewrite_logic.cpp`
- *... and 66 more nodes in this community*

## Relationships

- [Community 176](Community_176.md) (89 shared connections)
- [Community 6](Community_6.md) (65 shared connections)
- [Community 12](Community_12.md) (35 shared connections)
- [Community 7](Community_7.md) (27 shared connections)
- [Community 359](Community_359.md) (15 shared connections)
- [Community 81](Community_81.md) (14 shared connections)
- [Community 13](Community_13.md) (13 shared connections)
- [Community 415](Community_415.md) (12 shared connections)
- [Community 28](Community_28.md) (11 shared connections)
- [Community 37](Community_37.md) (7 shared connections)
- [Community 160](Community_160.md) (6 shared connections)
- [Community 88](Community_88.md) (6 shared connections)

## Source Files

- `src/core/Bus.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_media_change_logic.cpp`

## Audit Trail

- EXTRACTED: 134 (18%)
- INFERRED: 625 (82%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*