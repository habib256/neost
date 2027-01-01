# Community 52

> 100 nodes

## Key Concepts

- **.setCallback()** (105 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (69 connections) — `src/core/Scheduler.hpp`
- **.reset()** (45 connections) — `src/core/YM2149.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.write8()** (28 connections) — `src/io/Ikbd.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.setScheduler()** (20 connections) — `src/io/Ikbd.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **Bus::peripheralReset()** (16 connections) — `src/core/Bus.cpp`
- **testMfpClock()** (16 connections) — `tests/mfp_clock_logic.cpp`
- **.receiveByte()** (15 connections) — `src/io/Mfp.hpp`
- **testMfpTimerLiveRead()** (15 connections) — `tests/selftest_logic.cpp`
- **.onVbl()** (12 connections) — `src/io/Ikbd.hpp`
- **.FdcRig()** (12 connections) — `tests/fuzz_diskimage.cpp`
- **.Rig()** (12 connections) — `tests/fdc_live_media_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_deleted_track_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_sector_rewrite_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_written_track_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_force_interrupt_logic.cpp`
- *... and 75 more nodes in this community*

## Relationships

- [Community 647](Community_647.md) (89 shared connections)
- [Community 6](Community_6.md) (72 shared connections)
- [Community 7](Community_7.md) (52 shared connections)
- [Community 505](Community_505.md) (39 shared connections)
- [Community 12](Community_12.md) (38 shared connections)
- [Community 899](Community_899.md) (14 shared connections)
- [Community 558](Community_558.md) (12 shared connections)
- [Community 200](Community_200.md) (12 shared connections)
- [Community 158](Community_158.md) (9 shared connections)
- [Community 13](Community_13.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 25](Community_25.md) (4 shared connections)

## Source Files

- `docs/IMPLEMENTED.md`
- `src/core/Bus.cpp`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 146 (18%)
- INFERRED: 659 (82%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*