# Community 627

> 192 nodes

## Key Concepts

- **.saver()** (128 connections) — `src/core/StateArchive.hpp`
- **.loader()** (127 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (109 connections) — `src/core/Scheduler.hpp`
- **.read8()** (71 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (41 connections) — `src/core/Scheduler.hpp`
- **.now()** (37 connections) — `src/core/Scheduler.hpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.serialize()** (20 connections) — `src/io/Mfp.hpp`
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
- **testSccRxParity()** (15 connections) — `tests/scc_rx_parity_logic.cpp`
- **testBlitterRmw()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- *... and 167 more nodes in this community*

## Relationships

- [Community 460](Community_460.md) (120 shared connections)
- [Community 6](Community_6.md) (91 shared connections)
- [Community 653](Community_653.md) (89 shared connections)
- [Community 306](Community_306.md) (73 shared connections)
- [Community 562](Community_562.md) (40 shared connections)
- [Community 292](Community_292.md) (33 shared connections)
- [Community 334](Community_334.md) (27 shared connections)
- [Community 170](Community_170.md) (17 shared connections)
- [Community 10](Community_10.md) (13 shared connections)
- [Community 230](Community_230.md) (13 shared connections)
- [Community 37](Community_37.md) (12 shared connections)
- [Community 163](Community_163.md) (11 shared connections)

## Source Files

- `docs/PERFORMANCE.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/net/HayesModem.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 562 (47%)
- INFERRED: 645 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*