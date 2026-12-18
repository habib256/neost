# Community 605

> 220 nodes

## Key Concepts

- **.saver()** (134 connections) — `src/core/StateArchive.hpp`
- **.loader()** (133 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (113 connections) — `src/core/Scheduler.hpp`
- **.setCallback()** (103 connections) — `src/core/Scheduler.hpp`
- **.read8()** (72 connections) — `src/io/Mfp.hpp`
- **.setLiveClock()** (69 connections) — `src/core/Scheduler.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.now()** (44 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (42 connections) — `src/core/Scheduler.hpp`
- **.write8()** (28 connections) — `src/io/Ikbd.hpp`
- **testDmaSoundMono()** (25 connections) — `tests/dmasound_mono_logic.cpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **.stepInstruction()** (22 connections) — `src/core/Machine.hpp`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.setScheduler()** (20 connections) — `src/io/Ikbd.hpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **testMfpBreak()** (16 connections) — `tests/mfp_break_logic.cpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- *... and 195 more nodes in this community*

## Relationships

- [Community 405](Community_405.md) (105 shared connections)
- [Community 6](Community_6.md) (101 shared connections)
- [Community 592](Community_592.md) (87 shared connections)
- [Community 419](Community_419.md) (53 shared connections)
- [Community 7](Community_7.md) (40 shared connections)
- [Community 447](Community_447.md) (35 shared connections)
- [Community 698](Community_698.md) (27 shared connections)
- [Community 98](Community_98.md) (27 shared connections)
- [Community 95](Community_95.md) (25 shared connections)
- [Community 13](Community_13.md) (24 shared connections)
- [Community 20](Community_20.md) (22 shared connections)
- [Community 292](Community_292.md) (18 shared connections)

## Source Files

- `docs/TT_BRINGUP.md`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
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
- `tests/fdc_media_change_logic.cpp`

## Audit Trail

- EXTRACTED: 597 (40%)
- INFERRED: 905 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*