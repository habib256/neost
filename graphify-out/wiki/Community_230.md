# Community 230

> 128 nodes

## Key Concepts

- **.setCallback()** (101 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.read8()** (72 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (67 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (42 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.reset()** (40 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.write8()** (26 connections) — `src/io/Ikbd.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.setScheduler()** (18 connections) — `src/io/Ikbd.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **testMfpBreak()** (16 connections) — `tests/mfp_break_logic.cpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- *... and 103 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (72 shared connections)
- [Community 193](Community_193.md) (60 shared connections)
- [Community 71](Community_71.md) (46 shared connections)
- [Community 592](Community_592.md) (45 shared connections)
- [Community 483](Community_483.md) (41 shared connections)
- [Community 574](Community_574.md) (40 shared connections)
- [Community 12](Community_12.md) (34 shared connections)
- [Community 7](Community_7.md) (26 shared connections)
- [Community 95](Community_95.md) (15 shared connections)
- [Community 382](Community_382.md) (14 shared connections)
- [Community 292](Community_292.md) (11 shared connections)
- [Community 165](Community_165.md) (8 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Bus.cpp`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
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

- EXTRACTED: 224 (20%)
- INFERRED: 880 (80%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*