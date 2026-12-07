# Community 176

> 205 nodes

## Key Concepts

- **.saver()** (128 connections) — `src/core/StateArchive.hpp`
- **.loader()** (127 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (101 connections) — `src/core/Scheduler.hpp`
- **.read8()** (69 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (57 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (48 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (40 connections) — `src/core/Scheduler.hpp`
- **.now()** (31 connections) — `src/core/Scheduler.hpp`
- **.setScheduler()** (23 connections) — `src/io/Mfp.hpp`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.serialize()** (20 connections) — `src/io/Mfp.hpp`
- **testDmaSoundMono()** (20 connections) — `tests/dmasound_mono_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **testMfpBreak()** (16 connections) — `tests/mfp_break_logic.cpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- **testMfpRxFormat()** (16 connections) — `tests/mfp_rx_format_logic.cpp`
- **testMfpUnderrunClear()** (16 connections) — `tests/mfp_underrun_clear_logic.cpp`
- **testMfpUnderrun()** (16 connections) — `tests/mfp_underrun_logic.cpp`
- **testMfpClock()** (15 connections) — `tests/mfp_clock_logic.cpp`
- **testBlitterRmw()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- *... and 180 more nodes in this community*

## Relationships

- [Community 359](Community_359.md) (122 shared connections)
- [Community 44](Community_44.md) (86 shared connections)
- [Community 6](Community_6.md) (79 shared connections)
- [Community 46](Community_46.md) (72 shared connections)
- [Community 212](Community_212.md) (36 shared connections)
- [Community 292](Community_292.md) (32 shared connections)
- [Community 327](Community_327.md) (26 shared connections)
- [Community 170](Community_170.md) (19 shared connections)
- [Community 402](Community_402.md) (15 shared connections)
- [Community 10](Community_10.md) (14 shared connections)
- [Community 163](Community_163.md) (10 shared connections)
- [Community 67](Community_67.md) (10 shared connections)

## Source Files

- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`
- `tests/fuzz_diskimage.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`

## Audit Trail

- EXTRACTED: 575 (48%)
- INFERRED: 613 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*