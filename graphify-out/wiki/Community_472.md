# Community 472

> 259 nodes

## Key Concepts

- **main()** (260 connections) — `tests/selftest_logic.cpp`
- **.saver()** (133 connections) — `src/core/StateArchive.hpp`
- **.loader()** (132 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (110 connections) — `src/core/Scheduler.hpp`
- **.read8()** (72 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.read8()** (43 connections) — `src/io/Scc.hpp`
- **.serialize()** (42 connections) — `src/core/Scheduler.hpp`
- **.write8()** (39 connections) — `src/io/Scc.hpp`
- **.now()** (38 connections) — `src/core/Scheduler.hpp`
- **testDmaSoundMono()** (25 connections) — `tests/dmasound_mono_logic.cpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **testSccSerial()** (19 connections) — `tests/scc_serial_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **testSccAutoEcho()** (17 connections) — `tests/scc_auto_echo_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **testMfpBreak()** (16 connections) — `tests/mfp_break_logic.cpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- *... and 234 more nodes in this community*

## Relationships

- [Community 405](Community_405.md) (158 shared connections)
- [Community 28](Community_28.md) (81 shared connections)
- [Community 451](Community_451.md) (80 shared connections)
- [Community 6](Community_6.md) (61 shared connections)
- [Community 415](Community_415.md) (35 shared connections)
- [Community 292](Community_292.md) (35 shared connections)
- [Community 85](Community_85.md) (29 shared connections)
- [Community 437](Community_437.md) (26 shared connections)
- [Community 95](Community_95.md) (25 shared connections)
- [Community 9](Community_9.md) (25 shared connections)
- [Community 7](Community_7.md) (20 shared connections)
- [Community 750](Community_750.md) (20 shared connections)

## Source Files

- `docs/TT_BRINGUP.md`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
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
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 739 (45%)
- INFERRED: 900 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*