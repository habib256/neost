# Community 24

> 313 nodes

## Key Concepts

- **main()** (259 connections) — `tests/selftest_logic.cpp`
- **.saver()** (133 connections) — `src/core/StateArchive.hpp`
- **.loader()** (132 connections) — `src/core/StateArchive.hpp`
- **.runTo()** (110 connections) — `src/core/Scheduler.hpp`
- **.setCallback()** (101 connections) — `src/core/Scheduler.hpp`
- **.read8()** (72 connections) — `src/io/Mfp.hpp`
- **.nextDue()** (59 connections) — `src/core/Scheduler.hpp`
- **checkBool()** (56 connections) — `tests/selftest_logic.cpp`
- **.rawCyclesUntil()** (51 connections) — `src/core/Scheduler.hpp`
- **.serialize()** (42 connections) — `src/core/Scheduler.hpp`
- **.now()** (38 connections) — `src/core/Scheduler.hpp`
- **checkStr()** (26 connections) — `tests/selftest_logic.cpp`
- **testDmaSoundMono()** (25 connections) — `tests/dmasound_mono_logic.cpp`
- **.setScheduler()** (24 connections) — `src/io/Mfp.hpp`
- **Disquette (FDC WD1772 + DMA)** (23 connections) — `docs/IMPLEMENTED.md`
- **testMfpGpipLines()** (22 connections) — `tests/mfp_gpip_lines_logic.cpp`
- **checkHex()** (22 connections) — `tests/selftest_logic.cpp`
- **checkInt()** (22 connections) — `tests/selftest_logic.cpp`
- **.serialize()** (21 connections) — `src/io/Mfp.hpp`
- **.cyclesUntil()** (21 connections) — `src/core/Scheduler.hpp`
- **testMfpAsyncBreak()** (21 connections) — `tests/mfp_async_break_logic.cpp`
- **testAndroidRoms()** (20 connections) — `tests/selftest_logic.cpp`
- **testSccSerial()** (19 connections) — `tests/scc_serial_logic.cpp`
- **testMfpTurnaround()** (18 connections) — `tests/mfp_turnaround_logic.cpp`
- **testMfpRxTiming()** (17 connections) — `tests/mfp_rx_timing_logic.cpp`
- *... and 288 more nodes in this community*

## Relationships

- [Community 405](Community_405.md) (167 shared connections)
- [Community 6](Community_6.md) (116 shared connections)
- [Community 451](Community_451.md) (68 shared connections)
- [Community 9](Community_9.md) (63 shared connections)
- [Community 85](Community_85.md) (60 shared connections)
- [Community 437](Community_437.md) (54 shared connections)
- [Community 573](Community_573.md) (46 shared connections)
- [Community 292](Community_292.md) (45 shared connections)
- [Community 10](Community_10.md) (36 shared connections)
- [Community 71](Community_71.md) (26 shared connections)
- [Community 505](Community_505.md) (26 shared connections)
- [Community 13](Community_13.md) (21 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `docs/PERFORMANCE.md`
- `src/audio/MidiInHost.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `src/core/YM2149.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.hpp`
- `src/io/Scc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`

## Audit Trail

- EXTRACTED: 926 (47%)
- INFERRED: 1053 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*