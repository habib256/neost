# Community 505

> 185 nodes

## Key Concepts

- **.runTo()** (115 connections) — `src/core/Scheduler.hpp`
- **.setCallback()** (105 connections) — `src/core/Scheduler.hpp`
- **.write8()** (74 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (69 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (50 connections) — `src/core/Scheduler.hpp`
- **.now()** (47 connections) — `src/core/Scheduler.hpp`
- **.reset()** (44 connections) — `src/core/YM2149.hpp`
- **.serialize()** (43 connections) — `src/core/Scheduler.hpp`
- **.reset()** (41 connections) — `src/io/Fdc.hpp`
- **.write8()** (28 connections) — `src/io/Ikbd.hpp`
- **.setScheduler()** (28 connections) — `src/io/Fdc.hpp`
- **.stepInstruction()** (27 connections) — `src/core/Machine.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **testDmaSoundMono()** (26 connections) — `tests/dmasound_mono_logic.cpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.setScheduler()** (20 connections) — `src/io/Ikbd.hpp`
- **.cyclesUntil()** (20 connections) — `src/core/Scheduler.hpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **.setSoundSink()** (17 connections) — `src/io/Fdc.hpp`
- **testMfpBreak()** (17 connections) — `tests/mfp_break_logic.cpp`
- *... and 160 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (155 shared connections)
- [Community 200](Community_200.md) (124 shared connections)
- [Community 899](Community_899.md) (61 shared connections)
- [Community 12](Community_12.md) (41 shared connections)
- [Community 7](Community_7.md) (35 shared connections)
- [Community 558](Community_558.md) (29 shared connections)
- [Community 13](Community_13.md) (27 shared connections)
- [Community 158](Community_158.md) (22 shared connections)
- [Community 38](Community_38.md) (18 shared connections)
- [Community 292](Community_292.md) (14 shared connections)
- [Community 10](Community_10.md) (13 shared connections)
- [Community 244](Community_244.md) (13 shared connections)

## Source Files

- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/net/HayesModem.cpp`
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

## Audit Trail

- EXTRACTED: 335 (23%)
- INFERRED: 1095 (77%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*