# Community 39

> 165 nodes

## Key Concepts

- **.runTo()** (101 connections) — `src/core/Scheduler.hpp`
- **.setCallback()** (95 connections) — `src/core/Scheduler.hpp`
- **.write8()** (73 connections) — `src/io/Mfp.hpp`
- **.read8()** (69 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (65 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (57 connections) — `src/core/Scheduler.hpp`
- **.reset()** (40 connections) — `src/io/Fdc.hpp`
- **.serialize()** (40 connections) — `src/core/Scheduler.hpp`
- **.reset()** (34 connections) — `src/core/YM2149.hpp`
- **.now()** (31 connections) — `src/core/Scheduler.hpp`
- **.setScheduler()** (27 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.write8()** (23 connections) — `src/io/Ikbd.hpp`
- **.setScheduler()** (23 connections) — `src/io/Mfp.hpp`
- **.setHostWriteBack()** (22 connections) — `src/io/Fdc.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.serialize()** (20 connections) — `src/io/Mfp.hpp`
- **testDmaSoundMono()** (20 connections) — `tests/dmasound_mono_logic.cpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (19 connections) — `CHANGELOG.md`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- *... and 140 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (108 shared connections)
- [Community 142](Community_142.md) (77 shared connections)
- [Community 452](Community_452.md) (52 shared connections)
- [Community 88](Community_88.md) (49 shared connections)
- [Community 12](Community_12.md) (35 shared connections)
- [Community 7](Community_7.md) (30 shared connections)
- [Community 115](Community_115.md) (28 shared connections)
- [Community 435](Community_435.md) (17 shared connections)
- [Community 327](Community_327.md) (17 shared connections)
- [Community 116](Community_116.md) (15 shared connections)
- [Community 230](Community_230.md) (10 shared connections)
- [Community 28](Community_28.md) (10 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/DmaSound.hpp`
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
- `tests/dmasound_mono_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/fdc_live_media_logic.cpp`
- `tests/fdc_media_change_logic.cpp`

## Audit Trail

- EXTRACTED: 300 (23%)
- INFERRED: 1003 (77%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*