# Community 41

> 77 nodes

## Key Concepts

- **.setCallback()** (95 connections) — `src/core/Scheduler.hpp`
- **.setLiveClock()** (65 connections) — `src/core/Scheduler.hpp`
- **.reset()** (40 connections) — `src/io/Fdc.hpp`
- **.reset()** (34 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (27 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.write8()** (23 connections) — `src/io/Ikbd.hpp`
- **.setHostWriteBack()** (22 connections) — `src/io/Fdc.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **.setScheduler()** (16 connections) — `src/io/Ikbd.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **.setSoundSink()** (14 connections) — `src/io/Fdc.hpp`
- **.FdcRig()** (12 connections) — `tests/fuzz_diskimage.cpp`
- **.Rig()** (12 connections) — `tests/fdc_live_media_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_media_change_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_selection_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_deleted_track_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_sector_rewrite_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_written_track_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_written_marks_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_raw_track_overlay_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_raw_track_wrap_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_read_address_crc_logic.cpp`
- *... and 52 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (50 shared connections)
- [Community 39](Community_39.md) (49 shared connections)
- [Community 12](Community_12.md) (33 shared connections)
- [Community 7](Community_7.md) (27 shared connections)
- [Community 452](Community_452.md) (10 shared connections)
- [Community 99](Community_99.md) (9 shared connections)
- [Community 327](Community_327.md) (9 shared connections)
- [Community 13](Community_13.md) (8 shared connections)
- [Community 234](Community_234.md) (6 shared connections)
- [Community 88](Community_88.md) (6 shared connections)
- [Community 115](Community_115.md) (6 shared connections)
- [Community 230](Community_230.md) (5 shared connections)

## Source Files

- `src/core/Bus.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/blitter_share_gap_logic.cpp`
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

- EXTRACTED: 104 (18%)
- INFERRED: 485 (82%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*