# Community 467

> 130 nodes

## Key Concepts

- **.runTo()** (102 connections) — `src/core/Scheduler.hpp`
- **.setCallback()** (95 connections) — `src/core/Scheduler.hpp`
- **.write8()** (73 connections) — `src/io/Mfp.hpp`
- **.read8()** (69 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (65 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (57 connections) — `src/core/Scheduler.hpp`
- **.reset()** (40 connections) — `src/io/Fdc.hpp`
- **.reset()** (34 connections) — `src/core/YM2149.hpp`
- **.now()** (31 connections) — `src/core/Scheduler.hpp`
- **.setScheduler()** (27 connections) — `src/io/Fdc.hpp`
- **.setPortASink()** (26 connections) — `src/core/YM2149.hpp`
- **.write8()** (23 connections) — `src/io/Ikbd.hpp`
- **.setHostWriteBack()** (23 connections) — `src/io/Fdc.hpp`
- **.setScheduler()** (23 connections) — `src/io/Mfp.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.serialize()** (20 connections) — `src/io/Mfp.hpp`
- **testDmaSoundMono()** (20 connections) — `tests/dmasound_mono_logic.cpp`
- **testFdcTiming()** (18 connections) — `tests/fdc_timing_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **.setSoundSink()** (16 connections) — `src/io/Fdc.hpp`
- **.setScheduler()** (16 connections) — `src/io/Ikbd.hpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- **testMfpUnderrunClear()** (16 connections) — `tests/mfp_underrun_clear_logic.cpp`
- *... and 105 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (98 shared connections)
- [Community 18](Community_18.md) (92 shared connections)
- [Community 12](Community_12.md) (37 shared connections)
- [Community 475](Community_475.md) (32 shared connections)
- [Community 334](Community_334.md) (31 shared connections)
- [Community 7](Community_7.md) (23 shared connections)
- [Community 499](Community_499.md) (20 shared connections)
- [Community 287](Community_287.md) (17 shared connections)
- [Community 191](Community_191.md) (17 shared connections)
- [Community 13](Community_13.md) (17 shared connections)
- [Community 25](Community_25.md) (16 shared connections)
- [Community 20](Community_20.md) (16 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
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

- EXTRACTED: 212 (19%)
- INFERRED: 903 (81%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*