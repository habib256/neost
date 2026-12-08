# Community 627

> 210 nodes

## Key Concepts

- **.saver()** (128 connections) — `src/core/StateArchive.hpp`
- **.loader()** (127 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (101 connections) — `src/core/Scheduler.hpp`
- **.read8()** (69 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (57 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (40 connections) — `src/core/Scheduler.hpp`
- **.now()** (32 connections) — `src/core/Scheduler.hpp`
- **.setScheduler()** (23 connections) — `src/io/Mfp.hpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `CHANGELOG.md`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.serialize()** (20 connections) — `src/io/Mfp.hpp`
- **testDmaSoundMono()** (20 connections) — `tests/dmasound_mono_logic.cpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **testMfpBreak()** (16 connections) — `tests/mfp_break_logic.cpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- **testMfpRxFormat()** (16 connections) — `tests/mfp_rx_format_logic.cpp`
- **testMfpUnderrunClear()** (16 connections) — `tests/mfp_underrun_clear_logic.cpp`
- **testMfpUnderrun()** (16 connections) — `tests/mfp_underrun_logic.cpp`
- **testMfpClock()** (15 connections) — `tests/mfp_clock_logic.cpp`
- *... and 185 more nodes in this community*

## Relationships

- [Community 553](Community_553.md) (128 shared connections)
- [Community 653](Community_653.md) (88 shared connections)
- [Community 36](Community_36.md) (71 shared connections)
- [Community 6](Community_6.md) (57 shared connections)
- [Community 292](Community_292.md) (33 shared connections)
- [Community 607](Community_607.md) (26 shared connections)
- [Community 136](Community_136.md) (21 shared connections)
- [Community 10](Community_10.md) (20 shared connections)
- [Community 281](Community_281.md) (18 shared connections)
- [Community 230](Community_230.md) (15 shared connections)
- [Community 170](Community_170.md) (14 shared connections)
- [Community 88](Community_88.md) (12 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/fdc_acsi_logic.cpp`

## Audit Trail

- EXTRACTED: 604 (48%)
- INFERRED: 644 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*