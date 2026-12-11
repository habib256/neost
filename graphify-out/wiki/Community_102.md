# Community 102

> 149 nodes

## Key Concepts

- **main()** (247 connections) — `tests/selftest_logic.cpp`
- **selftest_logic.cpp** (124 connections) — `tests/selftest_logic.cpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.reset()** (52 connections) — `src/core/Machine.hpp`
- **checkBool()** (52 connections) — `tests/selftest_logic.cpp`
- **.write8()** (47 connections) — `src/core/Bus.hpp`
- **.read8()** (38 connections) — `src/core/Bus.hpp`
- **.run()** (31 connections) — `src/core/Cpu68k.hpp`
- **.read16()** (28 connections) — `src/core/Bus.hpp`
- **checkStr()** (26 connections) — `tests/selftest_logic.cpp`
- **Disquette (FDC WD1772 + DMA)** (23 connections) — `docs/IMPLEMENTED.md`
- **checkHex()** (22 connections) — `tests/selftest_logic.cpp`
- **checkInt()** (21 connections) — `tests/selftest_logic.cpp`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **.setDateTime()** (18 connections) — `src/io/Rtc.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **testCartridgeKey()** (18 connections) — `tests/selftest_logic.cpp`
- **testMidiZones()** (17 connections) — `tests/selftest_logic.cpp`
- **.read32()** (15 connections) — `src/core/Bus.hpp`
- **testDataCycle030()** (15 connections) — `tests/selftest_logic.cpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- **testMfpTimerLiveRead()** (15 connections) — `tests/selftest_logic.cpp`
- **testRtcElapsedDifferential()** (14 connections) — `tests/rtc_elapsed_differential_logic.cpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- *... and 124 more nodes in this community*

## Relationships

- [Community 467](Community_467.md) (125 shared connections)
- [Community 245](Community_245.md) (47 shared connections)
- [Community 230](Community_230.md) (44 shared connections)
- [Community 10](Community_10.md) (33 shared connections)
- [Community 41](Community_41.md) (28 shared connections)
- [Community 275](Community_275.md) (28 shared connections)
- [Community 327](Community_327.md) (24 shared connections)
- [Community 397](Community_397.md) (23 shared connections)
- [Community 27](Community_27.md) (22 shared connections)
- [Community 52](Community_52.md) (22 shared connections)
- [Community 292](Community_292.md) (18 shared connections)
- [Community 557](Community_557.md) (18 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/gui/NavRepeat.hpp`
- `src/gui/StKeysSymbolic.cpp`
- `src/io/Rtc.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/ikbd_clock_rate_logic.cpp`
- `tests/ikbd_cpu_serial_logic.cpp`
- `tests/libretro_frontier_logic.cpp`

## Audit Trail

- EXTRACTED: 492 (41%)
- INFERRED: 696 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*