# Community 402

> 128 nodes

## Key Concepts

- **main()** (247 connections) — `tests/selftest_logic.cpp`
- **selftest_logic.cpp** (125 connections) — `tests/selftest_logic.cpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **checkBool()** (52 connections) — `tests/selftest_logic.cpp`
- **.run()** (31 connections) — `src/core/Cpu68k.hpp`
- **.read16()** (29 connections) — `src/core/Bus.hpp`
- **checkStr()** (26 connections) — `tests/selftest_logic.cpp`
- **checkHex()** (22 connections) — `tests/selftest_logic.cpp`
- **Disquette (FDC WD1772 + DMA)** (22 connections) — `docs/IMPLEMENTED.md`
- **checkInt()** (21 connections) — `tests/selftest_logic.cpp`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
- **testAndroidRoms()** (20 connections) — `tests/selftest_logic.cpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **.setDateTime()** (18 connections) — `src/io/Rtc.hpp`
- **testCartridgeKey()** (18 connections) — `tests/selftest_logic.cpp`
- **testMidiZones()** (17 connections) — `tests/selftest_logic.cpp`
- **.read32()** (16 connections) — `src/core/Bus.hpp`
- **testDataCycle030()** (15 connections) — `tests/selftest_logic.cpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- **testMfpTimerLiveRead()** (15 connections) — `tests/selftest_logic.cpp`
- **testRtcElapsedDifferential()** (14 connections) — `tests/rtc_elapsed_differential_logic.cpp`
- **testMmioFidelity()** (13 connections) — `tests/mmio_fidelity_logic.cpp`
- **testRtcBank()** (13 connections) — `tests/rtc_bank_logic.cpp`
- **testRtcWriteOnly()** (13 connections) — `tests/rtc_write_only_logic.cpp`
- **.setSecondCycles()** (12 connections) — `src/io/Rtc.hpp`
- *... and 103 more nodes in this community*

## Relationships

- [Community 214](Community_214.md) (110 shared connections)
- [Community 9](Community_9.md) (43 shared connections)
- [Community 475](Community_475.md) (35 shared connections)
- [Community 127](Community_127.md) (26 shared connections)
- [Community 594](Community_594.md) (25 shared connections)
- [Community 87](Community_87.md) (23 shared connections)
- [Community 573](Community_573.md) (23 shared connections)
- [Community 10](Community_10.md) (22 shared connections)
- [Community 27](Community_27.md) (19 shared connections)
- [Community 467](Community_467.md) (17 shared connections)
- [Community 557](Community_557.md) (17 shared connections)
- [Community 25](Community_25.md) (16 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `src/audio/MidiInHost.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/YM2149.hpp`
- `src/io/Rtc.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/ikbd_clock_rate_logic.cpp`
- `tests/ikbd_cpu_serial_logic.cpp`
- `tests/libretro_frontier_logic.cpp`
- `tests/machine_mfp_tx_logic.cpp`
- `tests/machine_midi_logic.cpp`
- `tests/mfp_mmio_decode_logic.cpp`
- `tests/mfp_mode_change_logic.cpp`
- `tests/mfp_pulse_logic.cpp`
- `tests/mmio_fidelity_logic.cpp`

## Audit Trail

- EXTRACTED: 434 (42%)
- INFERRED: 609 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*