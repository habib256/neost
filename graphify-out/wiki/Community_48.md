# Community 48

> 190 nodes

## Key Concepts

- **.runTo()** (114 connections) — `src/core/Scheduler.hpp`
- **.setCallback()** (103 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.read8()** (72 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (69 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (52 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (42 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (41 connections) — `src/core/YM2149.hpp`
- **.write8()** (28 connections) — `src/io/Ikbd.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.setScheduler()** (20 connections) — `src/io/Ikbd.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- *... and 165 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (138 shared connections)
- [Community 593](Community_593.md) (105 shared connections)
- [Community 899](Community_899.md) (46 shared connections)
- [Community 12](Community_12.md) (38 shared connections)
- [Community 20](Community_20.md) (34 shared connections)
- [Community 505](Community_505.md) (31 shared connections)
- [Community 264](Community_264.md) (25 shared connections)
- [Community 24](Community_24.md) (25 shared connections)
- [Community 7](Community_7.md) (23 shared connections)
- [Community 13](Community_13.md) (16 shared connections)
- [Community 292](Community_292.md) (15 shared connections)
- [Community 143](Community_143.md) (14 shared connections)

## Source Files

- `docs/IMPLEMENTED.md`
- `src/core/Machine.cpp`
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
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 313 (23%)
- INFERRED: 1043 (77%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*