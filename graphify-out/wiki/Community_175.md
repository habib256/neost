# Community 175

> 299 nodes

## Key Concepts

- **main()** (260 connections) — `tests/selftest_logic.cpp`
- **.saver()** (133 connections) — `src/core/StateArchive.hpp`
- **.loader()** (132 connections) — `src/core/StateArchive.hpp`
- **selftest_logic.cpp** (129 connections) — `tests/selftest_logic.cpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **checkBool()** (57 connections) — `tests/selftest_logic.cpp`
- **.write8()** (48 connections) — `src/core/Bus.hpp`
- **.read8()** (43 connections) — `src/io/Scc.hpp`
- **.read8()** (40 connections) — `src/core/Bus.hpp`
- **.write8()** (39 connections) — `src/io/Scc.hpp`
- **.run()** (35 connections) — `src/core/Cpu68k.hpp`
- **.read16()** (30 connections) — `src/core/Bus.hpp`
- **checkStr()** (26 connections) — `tests/selftest_logic.cpp`
- **.saveState()** (22 connections) — `src/core/Machine.hpp`
- **checkHex()** (22 connections) — `tests/selftest_logic.cpp`
- **checkInt()** (22 connections) — `tests/selftest_logic.cpp`
- **Disquette (FDC WD1772 + DMA)** (22 connections) — `docs/IMPLEMENTED.md`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
- **testAndroidRoms()** (20 connections) — `tests/selftest_logic.cpp`
- **Audio** (20 connections) — `docs/IMPLEMENTED.md`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **testSccSerial()** (19 connections) — `tests/scc_serial_logic.cpp`
- **.read32()** (18 connections) — `src/core/Bus.hpp`
- **.setDateTime()** (18 connections) — `src/io/Rtc.hpp`
- *... and 274 more nodes in this community*

## Relationships

- [Community 230](Community_230.md) (143 shared connections)
- [Community 405](Community_405.md) (134 shared connections)
- [Community 14](Community_14.md) (65 shared connections)
- [Community 541](Community_541.md) (46 shared connections)
- [Community 9](Community_9.md) (45 shared connections)
- [Community 723](Community_723.md) (44 shared connections)
- [Community 292](Community_292.md) (42 shared connections)
- [Community 319](Community_319.md) (38 shared connections)
- [Community 10](Community_10.md) (38 shared connections)
- [Community 85](Community_85.md) (30 shared connections)
- [Community 757](Community_757.md) (26 shared connections)
- [Community 28](Community_28.md) (24 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `src/android/AndroidRoms.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/StateArchive.hpp`
- `src/core/YM2149.hpp`
- `src/io/Rtc.hpp`
- `src/io/Scc.hpp`
- `src/io/TtRtc.cpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/acsi_write_destination_logic.cpp`
- `tests/blitter_reset_instruction_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/cdrom_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`

## Audit Trail

- EXTRACTED: 993 (51%)
- INFERRED: 942 (49%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*