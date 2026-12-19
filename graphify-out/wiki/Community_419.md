# Community 419

> 251 nodes

## Key Concepts

- **.saver()** (134 connections) — `src/core/StateArchive.hpp`
- **.loader()** (133 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (114 connections) — `src/core/Scheduler.hpp`
- **.setCallback()** (103 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.read8()** (72 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (69 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.now()** (44 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (42 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (40 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **testDmaSoundMono()** (25 connections) — `tests/dmasound_mono_logic.cpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **testSccSerial()** (19 connections) — `tests/scc_serial_logic.cpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- *... and 226 more nodes in this community*

## Relationships

- [Community 405](Community_405.md) (130 shared connections)
- [Community 592](Community_592.md) (122 shared connections)
- [Community 6](Community_6.md) (119 shared connections)
- [Community 292](Community_292.md) (45 shared connections)
- [Community 12](Community_12.md) (37 shared connections)
- [Community 605](Community_605.md) (36 shared connections)
- [Community 85](Community_85.md) (36 shared connections)
- [Community 545](Community_545.md) (33 shared connections)
- [Community 303](Community_303.md) (29 shared connections)
- [Community 20](Community_20.md) (24 shared connections)
- [Community 447](Community_447.md) (20 shared connections)
- [Community 206](Community_206.md) (17 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/TT_BRINGUP.md`
- `src/core/DmaSound.hpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/blitter_share_gap_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`

## Audit Trail

- EXTRACTED: 645 (36%)
- INFERRED: 1150 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*