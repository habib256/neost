# Community 451

> 279 nodes

## Key Concepts

- **.saver()** (130 connections) — `src/core/StateArchive.hpp`
- **.loader()** (129 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (110 connections) — `src/core/Scheduler.hpp`
- **.setCallback()** (101 connections) — `src/core/Scheduler.hpp`
- **.read8()** (71 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (67 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (41 connections) — `src/core/Scheduler.hpp`
- **.now()** (37 connections) — `src/core/Scheduler.hpp`
- **.write8()** (26 connections) — `src/io/Ikbd.hpp`
- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.serialize()** (20 connections) — `src/io/Mfp.hpp`
- **testDmaSoundMono()** (20 connections) — `tests/dmasound_mono_logic.cpp`
- **testSccSerial()** (19 connections) — `tests/scc_serial_logic.cpp`
- **.setScheduler()** (18 connections) — `src/io/Ikbd.hpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **testSccAutoEcho()** (17 connections) — `tests/scc_auto_echo_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- *... and 254 more nodes in this community*

## Relationships

- [Community 405](Community_405.md) (153 shared connections)
- [Community 24](Community_24.md) (129 shared connections)
- [Community 6](Community_6.md) (92 shared connections)
- [Community 87](Community_87.md) (75 shared connections)
- [Community 292](Community_292.md) (44 shared connections)
- [Community 428](Community_428.md) (38 shared connections)
- [Community 437](Community_437.md) (33 shared connections)
- [Community 85](Community_85.md) (31 shared connections)
- [Community 79](Community_79.md) (28 shared connections)
- [Community 9](Community_9.md) (24 shared connections)
- [Community 7](Community_7.md) (22 shared connections)
- [Community 290](Community_290.md) (20 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `src/core/DmaSound.hpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/blitter_share_gap_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`

## Audit Trail

- EXTRACTED: 687 (42%)
- INFERRED: 943 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*