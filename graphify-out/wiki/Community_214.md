# Community 214

> 182 nodes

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
- **.reset()** (37 connections) — `src/core/YM2149.hpp`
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
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- *... and 157 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (137 shared connections)
- [Community 87](Community_87.md) (104 shared connections)
- [Community 475](Community_475.md) (53 shared connections)
- [Community 12](Community_12.md) (36 shared connections)
- [Community 191](Community_191.md) (32 shared connections)
- [Community 437](Community_437.md) (27 shared connections)
- [Community 85](Community_85.md) (25 shared connections)
- [Community 10](Community_10.md) (23 shared connections)
- [Community 7](Community_7.md) (22 shared connections)
- [Community 292](Community_292.md) (22 shared connections)
- [Community 195](Community_195.md) (19 shared connections)
- [Community 71](Community_71.md) (12 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.cpp`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_transfer_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/blitter_share_gap_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`

## Audit Trail

- EXTRACTED: 325 (23%)
- INFERRED: 1081 (77%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*