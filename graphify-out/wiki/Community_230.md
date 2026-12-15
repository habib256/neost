# Community 230

> 102 nodes

## Key Concepts

- **.setCallback()** (101 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (67 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (40 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.write8()** (26 connections) — `src/io/Ikbd.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.setScheduler()** (18 connections) — `src/io/Ikbd.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **Rig** (16 connections) — `tests/ikbd_sci_framing_logic.cpp`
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
- *... and 77 more nodes in this community*

## Relationships

- [Community 592](Community_592.md) (77 shared connections)
- [Community 6](Community_6.md) (57 shared connections)
- [Community 12](Community_12.md) (38 shared connections)
- [Community 7](Community_7.md) (26 shared connections)
- [Community 574](Community_574.md) (19 shared connections)
- [Community 28](Community_28.md) (14 shared connections)
- [Community 405](Community_405.md) (13 shared connections)
- [Community 447](Community_447.md) (11 shared connections)
- [Community 193](Community_193.md) (9 shared connections)
- [Community 85](Community_85.md) (8 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 9](Community_9.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Bus.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_share_gap_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_live_media_logic.cpp`

## Audit Trail

- EXTRACTED: 137 (19%)
- INFERRED: 583 (81%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*