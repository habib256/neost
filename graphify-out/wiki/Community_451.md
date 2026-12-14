# Community 451

> 45 nodes

## Key Concepts

- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (39 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **.FdcRig()** (12 connections) — `tests/fuzz_diskimage.cpp`
- **.Rig()** (12 connections) — `tests/fdc_live_media_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_media_change_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_selection_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_deleted_track_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_sector_rewrite_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_written_track_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_raw_track_overlay_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_read_address_crc_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_sector_dam_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_written_marks_logic.cpp`
- **.Rig()** (11 connections) — `tests/fdc_sector_size_switch_logic.cpp`
- **.Rig()** (11 connections) — `tests/fdc_track_id_location_logic.cpp`
- **.Rig()** (11 connections) — `tests/stx_absent_track_logic.cpp`
- *... and 20 more nodes in this community*

## Relationships

- [Community 24](Community_24.md) (78 shared connections)
- [Community 6](Community_6.md) (52 shared connections)
- [Community 12](Community_12.md) (31 shared connections)
- [Community 28](Community_28.md) (11 shared connections)
- [Community 100](Community_100.md) (9 shared connections)
- [Community 696](Community_696.md) (8 shared connections)
- [Community 79](Community_79.md) (7 shared connections)
- [Community 611](Community_611.md) (6 shared connections)
- [Community 499](Community_499.md) (4 shared connections)
- [Community 415](Community_415.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 13](Community_13.md) (3 shared connections)

## Source Files

- `src/core/Bus.cpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/fdc_selection_logic.cpp`
- `tests/fdc_timing_logic.cpp`
- `tests/fdc_track_id_location_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`
- `tests/fuzz_diskimage.cpp`
- `tests/ipf_image_logic.cpp`

## Audit Trail

- EXTRACTED: 69 (16%)
- INFERRED: 356 (84%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*