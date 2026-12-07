# Community 39

> 163 nodes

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
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.setScheduler()** (23 connections) — `src/io/Mfp.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.serialize()** (20 connections) — `src/io/Mfp.hpp`
- **testDmaSoundMono()** (20 connections) — `tests/dmasound_mono_logic.cpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **.setScheduler()** (16 connections) — `src/io/Ikbd.hpp`
- *... and 138 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (103 shared connections)
- [Community 415](Community_415.md) (53 shared connections)
- [Community 359](Community_359.md) (50 shared connections)
- [Community 383](Community_383.md) (42 shared connections)
- [Community 12](Community_12.md) (35 shared connections)
- [Community 115](Community_115.md) (29 shared connections)
- [Community 24](Community_24.md) (26 shared connections)
- [Community 7](Community_7.md) (25 shared connections)
- [Community 327](Community_327.md) (19 shared connections)
- [Community 88](Community_88.md) (18 shared connections)
- [Community 116](Community_116.md) (17 shared connections)
- [Community 234](Community_234.md) (12 shared connections)

## Source Files

- `docs/HATARI_MAPPING.md`
- `src/core/Bus.cpp`
- `src/core/DmaSound.hpp`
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

- EXTRACTED: 295 (23%)
- INFERRED: 984 (77%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*