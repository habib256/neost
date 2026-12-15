# Community 472

> 249 nodes

## Key Concepts

- **.saver()** (133 connections) — `src/core/StateArchive.hpp`
- **.loader()** (132 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (110 connections) — `src/core/Scheduler.hpp`
- **.setCallback()** (101 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.read8()** (72 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (67 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (42 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (40 connections) — `src/core/YM2149.hpp`
- **.now()** (38 connections) — `src/core/Scheduler.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.write8()** (26 connections) — `src/io/Ikbd.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **testDmaSoundMono()** (25 connections) — `tests/dmasound_mono_logic.cpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **testSccSerial()** (19 connections) — `tests/scc_serial_logic.cpp`
- **.setScheduler()** (18 connections) — `src/io/Ikbd.hpp`
- *... and 224 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (144 shared connections)
- [Community 24](Community_24.md) (122 shared connections)
- [Community 405](Community_405.md) (114 shared connections)
- [Community 7](Community_7.md) (38 shared connections)
- [Community 437](Community_437.md) (37 shared connections)
- [Community 12](Community_12.md) (34 shared connections)
- [Community 292](Community_292.md) (27 shared connections)
- [Community 95](Community_95.md) (27 shared connections)
- [Community 85](Community_85.md) (26 shared connections)
- [Community 100](Community_100.md) (23 shared connections)
- [Community 9](Community_9.md) (20 shared connections)
- [Community 13](Community_13.md) (19 shared connections)

## Source Files

- `docs/PERFORMANCE.md`
- `docs/TT_BRINGUP.md`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`

## Audit Trail

- EXTRACTED: 641 (36%)
- INFERRED: 1130 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*