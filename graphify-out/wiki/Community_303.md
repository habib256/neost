# Community 303

> 102 nodes

## Key Concepts

- **.setCallback()** (101 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (67 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (36 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.write8()** (26 connections) — `src/io/Ikbd.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.setScheduler()** (18 connections) — `src/io/Ikbd.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **.setSoundSink()** (16 connections) — `src/io/Fdc.hpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- **testMfpRxFormat()** (16 connections) — `tests/mfp_rx_format_logic.cpp`
- **testMfpClock()** (15 connections) — `tests/mfp_clock_logic.cpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **.FdcRig()** (12 connections) — `tests/fuzz_diskimage.cpp`
- **.Rig()** (12 connections) — `tests/fdc_live_media_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_media_change_logic.cpp`
- **.Rig()** (12 connections) — `tests/fdc_selection_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_deleted_track_logic.cpp`
- **.Rig()** (12 connections) — `tests/stx_sector_rewrite_logic.cpp`
- *... and 77 more nodes in this community*

## Relationships

- [Community 653](Community_653.md) (73 shared connections)
- [Community 6](Community_6.md) (73 shared connections)
- [Community 12](Community_12.md) (37 shared connections)
- [Community 18](Community_18.md) (35 shared connections)
- [Community 7](Community_7.md) (21 shared connections)
- [Community 245](Community_245.md) (15 shared connections)
- [Community 292](Community_292.md) (11 shared connections)
- [Community 114](Community_114.md) (10 shared connections)
- [Community 28](Community_28.md) (10 shared connections)
- [Community 10](Community_10.md) (8 shared connections)
- [Community 334](Community_334.md) (8 shared connections)
- [Community 37](Community_37.md) (8 shared connections)

## Source Files

- `src/core/Bus.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/net/HayesModem.cpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`

## Audit Trail

- EXTRACTED: 152 (19%)
- INFERRED: 652 (81%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*