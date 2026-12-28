# Community 48

> 97 nodes

## Key Concepts

- **.setCallback()** (104 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (69 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (41 connections) — `src/core/YM2149.hpp`
- **.write8()** (28 connections) — `src/io/Ikbd.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.setScheduler()** (20 connections) — `src/io/Ikbd.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **Bus::peripheralReset()** (16 connections) — `src/core/Bus.cpp`
- **.onVbl()** (12 connections) — `src/io/Ikbd.hpp`
- **.MegaSteRig()** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.FdcRig()** (12 connections) — `tests/fuzz_diskimage.cpp`
- **.Rig()** (12 connections) — `tests/fdc_live_media_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_deleted_track_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_sector_rewrite_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_written_track_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_media_change_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_selection_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_raw_track_overlay_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- *... and 72 more nodes in this community*

## Relationships

- [Community 505](Community_505.md) (93 shared connections)
- [Community 6](Community_6.md) (57 shared connections)
- [Community 12](Community_12.md) (35 shared connections)
- [Community 7](Community_7.md) (34 shared connections)
- [Community 9](Community_9.md) (21 shared connections)
- [Community 802](Community_802.md) (9 shared connections)
- [Community 899](Community_899.md) (8 shared connections)
- [Community 244](Community_244.md) (8 shared connections)
- [Community 13](Community_13.md) (6 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 264](Community_264.md) (5 shared connections)
- [Community 154](Community_154.md) (5 shared connections)

## Source Files

- `src/core/Bus.cpp`
- `src/core/Machine.cpp`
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

- EXTRACTED: 138 (19%)
- INFERRED: 601 (81%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*