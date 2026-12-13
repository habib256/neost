# Community 87

> 107 nodes

## Key Concepts

- **.setCallback()** (101 connections) — `src/core/Scheduler.hpp`
- **.setLiveClock()** (67 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (37 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.write8()** (26 connections) — `src/io/Ikbd.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.setScheduler()** (18 connections) — `src/io/Ikbd.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **Rig** (16 connections) — `tests/ikbd_sci_framing_logic.cpp`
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
- *... and 82 more nodes in this community*

## Relationships

- [Community 451](Community_451.md) (57 shared connections)
- [Community 6](Community_6.md) (51 shared connections)
- [Community 12](Community_12.md) (34 shared connections)
- [Community 7](Community_7.md) (23 shared connections)
- [Community 24](Community_24.md) (17 shared connections)
- [Community 405](Community_405.md) (12 shared connections)
- [Community 85](Community_85.md) (12 shared connections)
- [Community 290](Community_290.md) (10 shared connections)
- [Community 28](Community_28.md) (10 shared connections)
- [Community 25](Community_25.md) (9 shared connections)
- [Community 437](Community_437.md) (9 shared connections)
- [Community 32](Community_32.md) (7 shared connections)

## Source Files

- `src/core/Bus.cpp`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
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

## Audit Trail

- EXTRACTED: 145 (22%)
- INFERRED: 511 (78%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*