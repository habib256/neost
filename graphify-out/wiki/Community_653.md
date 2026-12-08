# Community 653

> 202 nodes

## Key Concepts

- **main()** (239 connections) — `tests/selftest_logic.cpp`
- **.saver()** (128 connections) — `src/core/StateArchive.hpp`
- **.loader()** (127 connections) — `src/core/StateArchive.hpp`
- **selftest_logic.cpp** (120 connections) — `tests/selftest_logic.cpp`
- **checkBool()** (50 connections) — `tests/selftest_logic.cpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.ok()** (32 connections) — `src/core/StateArchive.hpp`
- **.read16()** (27 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **checkStr()** (25 connections) — `tests/selftest_logic.cpp`
- **checkHex()** (22 connections) — `tests/selftest_logic.cpp`
- **netusbeeSelfTest()** (20 connections) — `src/headless/main_headless.cpp`
- **checkInt()** (20 connections) — `tests/selftest_logic.cpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **testCartridgeKey()** (18 connections) — `tests/selftest_logic.cpp`
- **testMidiZones()** (17 connections) — `tests/selftest_logic.cpp`
- **testMfpTimerLiveRead()** (15 connections) — `tests/selftest_logic.cpp`
- **testSccExtStatus()** (14 connections) — `tests/scc_ext_status_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **testMfpMmioDecode()** (12 connections) — `tests/mfp_mmio_decode_logic.cpp`
- **testMidiTxControl()** (12 connections) — `tests/midi_tx_control_logic.cpp`
- **testAciaResetHoldsTx()** (12 connections) — `tests/selftest_logic.cpp`
- **testMidiInJitter()** (12 connections) — `tests/selftest_logic.cpp`
- *... and 177 more nodes in this community*

## Relationships

- [Community 553](Community_553.md) (129 shared connections)
- [Community 18](Community_18.md) (101 shared connections)
- [Community 100](Community_100.md) (47 shared connections)
- [Community 23](Community_23.md) (37 shared connections)
- [Community 482](Community_482.md) (35 shared connections)
- [Community 230](Community_230.md) (33 shared connections)
- [Community 550](Community_550.md) (29 shared connections)
- [Community 292](Community_292.md) (25 shared connections)
- [Community 6](Community_6.md) (25 shared connections)
- [Community 61](Community_61.md) (24 shared connections)
- [Community 8](Community_8.md) (22 shared connections)
- [Community 163](Community_163.md) (22 shared connections)

## Source Files

- `src/audio/MidiInHost.hpp`
- `src/core/Bus.hpp`
- `src/core/StateArchive.hpp`
- `src/core/YM2149.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Scc.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/fdc_acsi_logic.cpp`

## Audit Trail

- EXTRACTED: 794 (58%)
- INFERRED: 581 (42%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*