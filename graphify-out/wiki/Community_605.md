# Community 605

> 231 nodes

## Key Concepts

- **main()** (275 connections) — `tests/selftest_logic.cpp`
- **.saver()** (136 connections) — `src/core/StateArchive.hpp`
- **.loader()** (135 connections) — `src/core/StateArchive.hpp`
- **selftest_logic.cpp** (135 connections) — `tests/selftest_logic.cpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **checkBool()** (58 connections) — `tests/selftest_logic.cpp`
- **.write8()** (44 connections) — `src/core/YM2149.hpp`
- **.run()** (36 connections) — `src/core/Cpu68k.hpp`
- **checkStr()** (27 connections) — `tests/selftest_logic.cpp`
- **.saveState()** (25 connections) — `src/core/Machine.hpp`
- **Disquette (FDC WD1772 + DMA)** (24 connections) — `docs/IMPLEMENTED.md`
- **checkHex()** (22 connections) — `tests/selftest_logic.cpp`
- **checkInt()** (22 connections) — `tests/selftest_logic.cpp`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
- **Audio** (21 connections) — `docs/IMPLEMENTED.md`
- **testAndroidRoms()** (20 connections) — `tests/selftest_logic.cpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testCartridgeKey()** (18 connections) — `tests/selftest_logic.cpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **testMidiZones()** (17 connections) — `tests/selftest_logic.cpp`
- **testDataCycle030()** (15 connections) — `tests/selftest_logic.cpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- **testMfpTimerLiveRead()** (15 connections) — `tests/selftest_logic.cpp`
- **.synthesizeFrame()** (14 connections) — `src/core/YM2149.hpp`
- **testRtcBank()** (13 connections) — `tests/rtc_bank_logic.cpp`
- *... and 206 more nodes in this community*

## Relationships

- [Community 593](Community_593.md) (113 shared connections)
- [Community 405](Community_405.md) (98 shared connections)
- [Community 423](Community_423.md) (45 shared connections)
- [Community 795](Community_795.md) (43 shared connections)
- [Community 802](Community_802.md) (35 shared connections)
- [Community 292](Community_292.md) (28 shared connections)
- [Community 40](Community_40.md) (28 shared connections)
- [Community 664](Community_664.md) (23 shared connections)
- [Community 27](Community_27.md) (22 shared connections)
- [Community 757](Community_757.md) (22 shared connections)
- [Community 800](Community_800.md) (21 shared connections)
- [Community 151](Community_151.md) (19 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `docs/TT_BRINGUP.md`
- `src/audio/MidiInHost.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/StateArchive.hpp`
- `src/core/YM2149.hpp`
- `src/io/Rtc.hpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_state_bounds_logic.cpp`
- `tests/falcon_ide_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/fdc_acsi_logic.cpp`
- `tests/fdc_media_change_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`

## Audit Trail

- EXTRACTED: 873 (55%)
- INFERRED: 710 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*