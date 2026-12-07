# Community 46

> 136 nodes

## Key Concepts

- **.setCallback()** (101 connections) — `src/core/Scheduler.hpp`
- **.setLiveClock()** (67 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (36 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.write8()** (26 connections) — `src/io/Ikbd.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **.setScheduler()** (18 connections) — `src/io/Ikbd.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **Rig** (16 connections) — `tests/ikbd_sci_framing_logic.cpp`
- **.setSoundSink()** (16 connections) — `src/io/Fdc.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **testIkbdTxControl()** (13 connections) — `tests/ikbd_tx_control_logic.cpp`
- **Rig** (12 connections) — `tests/ikbd_autosend_logic.cpp`
- **Rig** (12 connections) — `tests/ikbd_sci_reset_logic.cpp`
- **.FdcRig()** (12 connections) — `tests/fuzz_diskimage.cpp`
- **.Rig()** (12 connections) — `tests/fdc_live_media_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_media_change_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_selection_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_deleted_track_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_sector_rewrite_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_written_track_logic.cpp`
- *... and 111 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (121 shared connections)
- [Community 44](Community_44.md) (44 shared connections)
- [Community 12](Community_12.md) (39 shared connections)
- [Community 7](Community_7.md) (36 shared connections)
- [Community 359](Community_359.md) (23 shared connections)
- [Community 212](Community_212.md) (17 shared connections)
- [Community 327](Community_327.md) (15 shared connections)
- [Community 82](Community_82.md) (12 shared connections)
- [Community 13](Community_13.md) (11 shared connections)
- [Community 28](Community_28.md) (10 shared connections)
- [Community 170](Community_170.md) (10 shared connections)
- [Community 71](Community_71.md) (9 shared connections)

## Source Files

- `docs/IMPLEMENTED.md`
- `src/core/Blitter.hpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/blitter_share_gap_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`

## Audit Trail

- EXTRACTED: 195 (24%)
- INFERRED: 614 (76%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*