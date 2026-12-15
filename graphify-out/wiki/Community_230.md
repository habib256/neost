# Community 230

> 111 nodes

## Key Concepts

- **.runTo()** (110 connections) — `src/core/Scheduler.hpp`
- **.read8()** (72 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.now()** (38 connections) — `src/core/Scheduler.hpp`
- **testDmaSoundMono()** (25 connections) — `tests/dmasound_mono_logic.cpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (20 connections) — `CHANGELOG.md`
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
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **testMfpRxIrqTiming()** (12 connections) — `tests/mfp_rx_irq_timing_logic.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- *... and 86 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (98 shared connections)
- [Community 472](Community_472.md) (66 shared connections)
- [Community 405](Community_405.md) (39 shared connections)
- [Community 451](Community_451.md) (32 shared connections)
- [Community 24](Community_24.md) (28 shared connections)
- [Community 13](Community_13.md) (17 shared connections)
- [Community 10](Community_10.md) (13 shared connections)
- [Community 100](Community_100.md) (11 shared connections)
- [Community 95](Community_95.md) (11 shared connections)
- [Community 71](Community_71.md) (9 shared connections)
- [Community 292](Community_292.md) (7 shared connections)
- [Community 9](Community_9.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FALCON_BRINGUP.md`
- `docs/PERFORMANCE.md`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/net/HayesModem.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`
- `tests/fuzz_diskimage.cpp`
- `tests/ikbd_sci_reset_logic.cpp`
- `tests/machine_timer_b_aer_logic.cpp`

## Audit Trail

- EXTRACTED: 215 (29%)
- INFERRED: 531 (71%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*