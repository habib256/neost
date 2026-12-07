# Community 176

> 163 nodes

## Key Concepts

- **.saver()** (128 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (101 connections) — `src/core/Scheduler.hpp`
- **.setCallback()** (95 connections) — `src/core/Scheduler.hpp`
- **.read8()** (69 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (65 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (57 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (48 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (40 connections) — `src/core/Scheduler.hpp`
- **.now()** (31 connections) — `src/core/Scheduler.hpp`
- **.write8()** (23 connections) — `src/io/Ikbd.hpp`
- **.setScheduler()** (23 connections) — `src/io/Mfp.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.serialize()** (20 connections) — `src/io/Mfp.hpp`
- **testDmaSoundMono()** (20 connections) — `tests/dmasound_mono_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **.setScheduler()** (16 connections) — `src/io/Ikbd.hpp`
- **testMfpBreak()** (16 connections) — `tests/mfp_break_logic.cpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- **testMfpRxFormat()** (16 connections) — `tests/mfp_rx_format_logic.cpp`
- **testMfpUnderrunClear()** (16 connections) — `tests/mfp_underrun_clear_logic.cpp`
- **testMfpUnderrun()** (16 connections) — `tests/mfp_underrun_logic.cpp`
- *... and 138 more nodes in this community*

## Relationships

- [Community 44](Community_44.md) (110 shared connections)
- [Community 23](Community_23.md) (76 shared connections)
- [Community 6](Community_6.md) (61 shared connections)
- [Community 41](Community_41.md) (56 shared connections)
- [Community 88](Community_88.md) (31 shared connections)
- [Community 438](Community_438.md) (29 shared connections)
- [Community 359](Community_359.md) (28 shared connections)
- [Community 292](Community_292.md) (21 shared connections)
- [Community 7](Community_7.md) (20 shared connections)
- [Community 402](Community_402.md) (15 shared connections)
- [Community 327](Community_327.md) (11 shared connections)
- [Community 81](Community_81.md) (10 shared connections)

## Source Files

- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`

## Audit Trail

- EXTRACTED: 392 (33%)
- INFERRED: 786 (67%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*