# Community 451

> 68 nodes

## Key Concepts

- **.setLiveClock()** (67 connections) — `src/core/Scheduler.hpp`
- **.write8()** (44 connections) — `src/core/YM2149.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (40 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **Audio** (21 connections) — `docs/IMPLEMENTED.md`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **machineHasDmaSound()** (14 connections) — `src/core/MachineType.hpp`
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
- *... and 43 more nodes in this community*

## Relationships

- [Community 24](Community_24.md) (68 shared connections)
- [Community 6](Community_6.md) (46 shared connections)
- [Community 12](Community_12.md) (34 shared connections)
- [Community 10](Community_10.md) (18 shared connections)
- [Community 13](Community_13.md) (14 shared connections)
- [Community 437](Community_437.md) (13 shared connections)
- [Community 28](Community_28.md) (13 shared connections)
- [Community 100](Community_100.md) (10 shared connections)
- [Community 405](Community_405.md) (10 shared connections)
- [Community 9](Community_9.md) (7 shared connections)
- [Community 282](Community_282.md) (7 shared connections)
- [Community 71](Community_71.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_share_gap_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 112 (20%)
- INFERRED: 452 (80%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*