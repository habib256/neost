# Community 419

> 48 nodes

## Key Concepts

- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (40 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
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
- **.Rig()** (11 connections) — `tests/fdc_mount_guard_logic.cpp`
- **PsgBusRig** (10 connections) — `tests/psg_odd_write_logic.cpp`
- *... and 23 more nodes in this community*

## Relationships

- [Community 605](Community_605.md) (53 shared connections)
- [Community 6](Community_6.md) (41 shared connections)
- [Community 12](Community_12.md) (34 shared connections)
- [Community 592](Community_592.md) (11 shared connections)
- [Community 36](Community_36.md) (9 shared connections)
- [Community 206](Community_206.md) (6 shared connections)
- [Community 102](Community_102.md) (4 shared connections)
- [Community 405](Community_405.md) (3 shared connections)
- [Community 314](Community_314.md) (3 shared connections)
- [Community 575](Community_575.md) (3 shared connections)
- [Community 619](Community_619.md) (2 shared connections)
- [Community 197](Community_197.md) (2 shared connections)

## Source Files

- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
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
- `tests/psg_odd_write_logic.cpp`
- `tests/psg_reset_logic.cpp`

## Audit Trail

- EXTRACTED: 65 (18%)
- INFERRED: 288 (82%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*