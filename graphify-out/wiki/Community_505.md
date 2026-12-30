# Community 505

> 134 nodes

## Key Concepts

- **.runTo()** (115 connections) — `src/core/Scheduler.hpp`
- **.read8()** (72 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.now()** (47 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (43 connections) — `src/core/Scheduler.hpp`
- **.stepInstruction()** (27 connections) — `src/core/Machine.hpp`
- **testDmaSoundMono()** (26 connections) — `tests/dmasound_mono_logic.cpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.cyclesUntil()** (20 connections) — `src/core/Scheduler.hpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpBreak()** (17 connections) — `tests/mfp_break_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **.serialize()** (16 connections) — `src/io/Ikbd.hpp`
- **testMfpClock()** (16 connections) — `tests/mfp_clock_logic.cpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- **testMfpRxFormat()** (16 connections) — `tests/mfp_rx_format_logic.cpp`
- **testMfpUnderrunClear()** (16 connections) — `tests/mfp_underrun_clear_logic.cpp`
- **testMfpUnderrun()** (16 connections) — `tests/mfp_underrun_logic.cpp`
- **Rig** (15 connections) — `tests/ikbd_cpu_serial_logic.cpp`
- **testBlitterRmw()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- *... and 109 more nodes in this community*

## Relationships

- [Community 756](Community_756.md) (72 shared connections)
- [Community 6](Community_6.md) (59 shared connections)
- [Community 593](Community_593.md) (57 shared connections)
- [Community 899](Community_899.md) (54 shared connections)
- [Community 9](Community_9.md) (51 shared connections)
- [Community 3](Community_3.md) (35 shared connections)
- [Community 558](Community_558.md) (16 shared connections)
- [Community 13](Community_13.md) (16 shared connections)
- [Community 38](Community_38.md) (13 shared connections)
- [Community 292](Community_292.md) (12 shared connections)
- [Community 244](Community_244.md) (11 shared connections)
- [Community 10](Community_10.md) (10 shared connections)

## Source Files

- `docs/PERFORMANCE.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/net/HayesModem.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`
- `tests/fdc_written_marks_logic.cpp`
- `tests/fuzz_diskimage.cpp`
- `tests/ikbd_cpu_serial_logic.cpp`
- `tests/ikbd_output_capacity_logic.cpp`
- `tests/ikbd_response_logic.cpp`
- `tests/ikbd_sci_reset_logic.cpp`
- `tests/ikbd_tx_control_logic.cpp`

## Audit Trail

- EXTRACTED: 280 (31%)
- INFERRED: 613 (69%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*