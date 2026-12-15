# Community 670

> 65 nodes

## Key Concepts

- **.setCallback()** (101 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (67 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (40 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **Bus::peripheralReset()** (15 connections) — `src/core/Bus.cpp`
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
- *... and 40 more nodes in this community*

## Relationships

- [Community 472](Community_472.md) (69 shared connections)
- [Community 6](Community_6.md) (63 shared connections)
- [Community 12](Community_12.md) (34 shared connections)
- [Community 451](Community_451.md) (19 shared connections)
- [Community 24](Community_24.md) (17 shared connections)
- [Community 405](Community_405.md) (12 shared connections)
- [Community 28](Community_28.md) (12 shared connections)
- [Community 100](Community_100.md) (10 shared connections)
- [Community 13](Community_13.md) (10 shared connections)
- [Community 187](Community_187.md) (9 shared connections)
- [Community 85](Community_85.md) (8 shared connections)
- [Community 437](Community_437.md) (8 shared connections)

## Source Files

- `src/core/Bus.cpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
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
- `tests/fdc_register_logic.cpp`
- `tests/fdc_sector_size_switch_logic.cpp`
- `tests/fdc_selection_logic.cpp`

## Audit Trail

- EXTRACTED: 92 (15%)
- INFERRED: 506 (85%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*