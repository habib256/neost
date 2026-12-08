# Community 653

> 273 nodes

## Key Concepts

- **.saver()** (128 connections) — `src/core/StateArchive.hpp`
- **.loader()** (127 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (109 connections) — `src/core/Scheduler.hpp`
- **.read8()** (71 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **.read8()** (43 connections) — `src/io/Scc.hpp`
- **.serialize()** (41 connections) — `src/core/Scheduler.hpp`
- **.write8()** (39 connections) — `src/io/Scc.hpp`
- **.now()** (37 connections) — `src/core/Scheduler.hpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **.serialize()** (20 connections) — `src/io/Mfp.hpp`
- **testDmaSoundMono()** (20 connections) — `tests/dmasound_mono_logic.cpp`
- **testSccSerial()** (19 connections) — `tests/scc_serial_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- **testMfpTx()** (17 connections) — `tests/mfp_tx_logic.cpp`
- **testSccAutoEcho()** (17 connections) — `tests/scc_auto_echo_logic.cpp`
- **.receiveByte()** (16 connections) — `src/io/Mfp.hpp`
- **testMfpBreak()** (16 connections) — `tests/mfp_break_logic.cpp`
- **testMfpRxEnable()** (16 connections) — `tests/mfp_rx_enable_logic.cpp`
- **testMfpRxFormat()** (16 connections) — `tests/mfp_rx_format_logic.cpp`
- **testMfpUnderrunClear()** (16 connections) — `tests/mfp_underrun_clear_logic.cpp`
- *... and 248 more nodes in this community*

## Relationships

- [Community 460](Community_460.md) (145 shared connections)
- [Community 18](Community_18.md) (134 shared connections)
- [Community 467](Community_467.md) (73 shared connections)
- [Community 6](Community_6.md) (56 shared connections)
- [Community 292](Community_292.md) (36 shared connections)
- [Community 402](Community_402.md) (32 shared connections)
- [Community 7](Community_7.md) (31 shared connections)
- [Community 562](Community_562.md) (26 shared connections)
- [Community 10](Community_10.md) (21 shared connections)
- [Community 334](Community_334.md) (21 shared connections)
- [Community 632](Community_632.md) (18 shared connections)
- [Community 114](Community_114.md) (14 shared connections)

## Source Files

- `docs/PERFORMANCE.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_media_change_logic.cpp`

## Audit Trail

- EXTRACTED: 698 (48%)
- INFERRED: 752 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*