# Community 627

> 215 nodes

## Key Concepts

- **main()** (242 connections) — `tests/selftest_logic.cpp`
- **.saver()** (128 connections) — `src/core/StateArchive.hpp`
- **.loader()** (127 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (109 connections) — `src/core/Scheduler.hpp`
- **.read8()** (71 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (41 connections) — `src/core/Scheduler.hpp`
- **.now()** (37 connections) — `src/core/Scheduler.hpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.serialize()** (20 connections) — `src/io/Mfp.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testSccSerial()** (19 connections) — `tests/scc_serial_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **testMfpBreak()** (16 connections) — `tests/mfp_break_logic.cpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- **testMfpRxFormat()** (16 connections) — `tests/mfp_rx_format_logic.cpp`
- **testMfpUnderrunClear()** (16 connections) — `tests/mfp_underrun_clear_logic.cpp`
- **testMfpUnderrun()** (16 connections) — `tests/mfp_underrun_logic.cpp`
- *... and 190 more nodes in this community*

## Relationships

- [Community 51](Community_51.md) (95 shared connections)
- [Community 6](Community_6.md) (90 shared connections)
- [Community 243](Community_243.md) (75 shared connections)
- [Community 653](Community_653.md) (62 shared connections)
- [Community 553](Community_553.md) (58 shared connections)
- [Community 292](Community_292.md) (38 shared connections)
- [Community 114](Community_114.md) (26 shared connections)
- [Community 334](Community_334.md) (22 shared connections)
- [Community 230](Community_230.md) (22 shared connections)
- [Community 170](Community_170.md) (21 shared connections)
- [Community 475](Community_475.md) (20 shared connections)
- [Community 125](Community_125.md) (19 shared connections)

## Source Files

- `docs/FALCON_BRINGUP.md`
- `docs/PERFORMANCE.md`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/net/HayesModem.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/fdc_mount_guard_logic.cpp`
- `tests/fdc_register_logic.cpp`

## Audit Trail

- EXTRACTED: 660 (46%)
- INFERRED: 777 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*