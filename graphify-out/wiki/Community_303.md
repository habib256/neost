# Community 303

> 170 nodes

## Key Concepts

- **.runTo()** (110 connections) — `src/core/Scheduler.hpp`
- **.setCallback()** (101 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.read8()** (71 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (67 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.serialize()** (41 connections) — `src/core/Scheduler.hpp`
- **.now()** (37 connections) — `src/core/Scheduler.hpp`
- **.reset()** (36 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.write8()** (26 connections) — `src/io/Ikbd.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.serialize()** (20 connections) — `src/io/Mfp.hpp`
- **testDmaSoundMono()** (20 connections) — `tests/dmasound_mono_logic.cpp`
- **.setScheduler()** (18 connections) — `src/io/Ikbd.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- *... and 145 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (140 shared connections)
- [Community 18](Community_18.md) (103 shared connections)
- [Community 245](Community_245.md) (49 shared connections)
- [Community 12](Community_12.md) (34 shared connections)
- [Community 653](Community_653.md) (29 shared connections)
- [Community 334](Community_334.md) (28 shared connections)
- [Community 402](Community_402.md) (24 shared connections)
- [Community 7](Community_7.md) (21 shared connections)
- [Community 13](Community_13.md) (20 shared connections)
- [Community 292](Community_292.md) (15 shared connections)
- [Community 41](Community_41.md) (14 shared connections)
- [Community 281](Community_281.md) (13 shared connections)

## Source Files

- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`

## Audit Trail

- EXTRACTED: 310 (23%)
- INFERRED: 1063 (77%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*