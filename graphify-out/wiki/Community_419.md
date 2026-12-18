# Community 419

> 120 nodes

## Key Concepts

- **.setCallback()** (103 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.read8()** (72 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (69 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (40 connections) — `src/core/YM2149.hpp`
- **.write8()** (28 connections) — `src/io/Ikbd.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.setScheduler()** (20 connections) — `src/io/Ikbd.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **testMfpBreak()** (16 connections) — `tests/mfp_break_logic.cpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- **testMfpRxFormat()** (16 connections) — `tests/mfp_rx_format_logic.cpp`
- **testMfpUnderrunClear()** (16 connections) — `tests/mfp_underrun_clear_logic.cpp`
- *... and 95 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (106 shared connections)
- [Community 592](Community_592.md) (96 shared connections)
- [Community 36](Community_36.md) (46 shared connections)
- [Community 12](Community_12.md) (36 shared connections)
- [Community 7](Community_7.md) (32 shared connections)
- [Community 405](Community_405.md) (32 shared connections)
- [Community 95](Community_95.md) (19 shared connections)
- [Community 230](Community_230.md) (15 shared connections)
- [Community 206](Community_206.md) (12 shared connections)
- [Community 447](Community_447.md) (7 shared connections)
- [Community 71](Community_71.md) (7 shared connections)
- [Community 314](Community_314.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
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

- EXTRACTED: 198 (19%)
- INFERRED: 830 (81%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*