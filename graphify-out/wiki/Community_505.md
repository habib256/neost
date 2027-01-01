# Community 505

> 308 nodes

## Key Concepts

- **main()** (291 connections) — `tests/selftest_logic.cpp`
- **.saver()** (146 connections) — `src/core/StateArchive.hpp`
- **.loader()** (145 connections) — `src/core/StateArchive.hpp`
- **selftest_logic.cpp** (141 connections) — `tests/selftest_logic.cpp`
- **checkBool()** (58 connections) — `tests/selftest_logic.cpp`
- **.write8()** (45 connections) — `src/core/YM2149.hpp`
- **.run()** (36 connections) — `src/core/Cpu68k.hpp`
- **checkStr()** (27 connections) — `tests/selftest_logic.cpp`
- **.saveState()** (25 connections) — `src/core/Machine.hpp`
- **testPortDevices()** (25 connections) — `tests/selftest_logic.cpp`
- **checkHex()** (24 connections) — `tests/selftest_logic.cpp`
- **checkInt()** (23 connections) — `tests/selftest_logic.cpp`
- **testCartridgeKey()** (18 connections) — `tests/selftest_logic.cpp`
- **testMidiZones()** (18 connections) — `tests/selftest_logic.cpp`
- **testDataCycle030()** (15 connections) — `tests/selftest_logic.cpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- **testCdRom()** (13 connections) — `tests/cdrom_logic.cpp`
- **testYmDacContinuity()** (13 connections) — `tests/selftest_logic.cpp`
- **testTtCback()** (13 connections) — `tests/tt_ciin_logic.cpp`
- **testCoreChecksumWitness()** (12 connections) — `tests/selftest_logic.cpp`
- **testMidiInJitter()** (12 connections) — `tests/selftest_logic.cpp`
- **testYmEnvelopeRestartEdge()** (12 connections) — `tests/selftest_logic.cpp`
- **ikbd_monitor_logic.cpp** (12 connections) — `tests/ikbd_monitor_logic.cpp`
- **ErrorModeRig** (11 connections) — `tests/scc_rx_error_mode_logic.cpp`
- **.setBreakpoint()** (11 connections) — `src/core/Cpu68k.hpp`
- *... and 283 more nodes in this community*

## Relationships

- [Community 899](Community_899.md) (230 shared connections)
- [Community 647](Community_647.md) (88 shared connections)
- [Community 20](Community_20.md) (51 shared connections)
- [Community 52](Community_52.md) (39 shared connections)
- [Community 200](Community_200.md) (35 shared connections)
- [Community 67](Community_67.md) (32 shared connections)
- [Community 27](Community_27.md) (19 shared connections)
- [Community 292](Community_292.md) (17 shared connections)
- [Community 895](Community_895.md) (16 shared connections)
- [Community 154](Community_154.md) (16 shared connections)
- [Community 163](Community_163.md) (14 shared connections)
- [Community 284](Community_284.md) (13 shared connections)

## Source Files

- `docs/IMPLEMENTED.md`
- `src/audio/MidiInHost.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/StateArchive.hpp`
- `src/core/YM2149.hpp`
- `src/gui/KioskMenu.hpp`
- `src/util/StatePath.hpp`
- `tests/acia_vpa_wait_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/board_wiring_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/env_lookup_logic.cpp`
- `tests/external_sync_logic.cpp`
- `tests/falcon_ide_logic.cpp`

## Audit Trail

- EXTRACTED: 1101 (66%)
- INFERRED: 567 (34%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*