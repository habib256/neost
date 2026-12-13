# Community 24

> 223 nodes

## Key Concepts

- **main()** (252 connections) — `tests/selftest_logic.cpp`
- **.saver()** (130 connections) — `src/core/StateArchive.hpp`
- **.loader()** (129 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (110 connections) — `src/core/Scheduler.hpp`
- **.read8()** (71 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (41 connections) — `src/core/Scheduler.hpp`
- **.now()** (37 connections) — `src/core/Scheduler.hpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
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
- *... and 198 more nodes in this community*

## Relationships

- [Community 405](Community_405.md) (122 shared connections)
- [Community 6](Community_6.md) (96 shared connections)
- [Community 583](Community_583.md) (72 shared connections)
- [Community 87](Community_87.md) (48 shared connections)
- [Community 81](Community_81.md) (28 shared connections)
- [Community 127](Community_127.md) (26 shared connections)
- [Community 95](Community_95.md) (20 shared connections)
- [Community 9](Community_9.md) (20 shared connections)
- [Community 10](Community_10.md) (17 shared connections)
- [Community 437](Community_437.md) (17 shared connections)
- [Community 65](Community_65.md) (17 shared connections)
- [Community 13](Community_13.md) (15 shared connections)

## Source Files

- `docs/TT_BRINGUP.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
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
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_media_change_logic.cpp`

## Audit Trail

- EXTRACTED: 673 (48%)
- INFERRED: 732 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*