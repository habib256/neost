# Community 592

> 197 nodes

## Key Concepts

- **.saver()** (134 connections) — `src/core/StateArchive.hpp`
- **.loader()** (133 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (112 connections) — `src/core/Scheduler.hpp`
- **.read8()** (72 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.now()** (44 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (42 connections) — `src/core/Scheduler.hpp`
- **testDmaSoundMono()** (25 connections) — `tests/dmasound_mono_logic.cpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **testMfpBreak()** (16 connections) — `tests/mfp_break_logic.cpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- **testMfpRxFormat()** (16 connections) — `tests/mfp_rx_format_logic.cpp`
- **testMfpUnderrunClear()** (16 connections) — `tests/mfp_underrun_clear_logic.cpp`
- **testMfpUnderrun()** (16 connections) — `tests/mfp_underrun_logic.cpp`
- **.serialize()** (15 connections) — `src/core/DmaSound.hpp`
- **testMfpClock()** (15 connections) — `tests/mfp_clock_logic.cpp`
- *... and 172 more nodes in this community*

## Relationships

- [Community 405](Community_405.md) (123 shared connections)
- [Community 36](Community_36.md) (90 shared connections)
- [Community 419](Community_419.md) (70 shared connections)
- [Community 6](Community_6.md) (58 shared connections)
- [Community 85](Community_85.md) (37 shared connections)
- [Community 292](Community_292.md) (31 shared connections)
- [Community 447](Community_447.md) (29 shared connections)
- [Community 7](Community_7.md) (27 shared connections)
- [Community 24](Community_24.md) (25 shared connections)
- [Community 13](Community_13.md) (17 shared connections)
- [Community 20](Community_20.md) (15 shared connections)
- [Community 163](Community_163.md) (15 shared connections)

## Source Files

- `docs/TT_BRINGUP.md`
- `src/core/DmaSound.hpp`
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

- EXTRACTED: 565 (47%)
- INFERRED: 649 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*