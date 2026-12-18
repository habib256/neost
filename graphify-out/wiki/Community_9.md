# Community 9

> 164 nodes

## Key Concepts

- **main()** (263 connections) — `tests/selftest_logic.cpp`
- **selftest_logic.cpp** (132 connections) — `tests/selftest_logic.cpp`
- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **checkBool()** (57 connections) — `tests/selftest_logic.cpp`
- **.write8()** (49 connections) — `src/core/Bus.hpp`
- **.write8()** (44 connections) — `src/core/YM2149.hpp`
- **.read8()** (40 connections) — `src/core/Bus.hpp`
- **.run()** (35 connections) — `src/core/Cpu68k.hpp`
- **.read16()** (30 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **checkStr()** (26 connections) — `tests/selftest_logic.cpp`
- **Disquette (FDC WD1772 + DMA)** (23 connections) — `docs/IMPLEMENTED.md`
- **.saveState()** (22 connections) — `src/core/Machine.hpp`
- **checkHex()** (22 connections) — `tests/selftest_logic.cpp`
- **checkInt()** (22 connections) — `tests/selftest_logic.cpp`
- **.loadState()** (21 connections) — `src/core/Machine.hpp`
- **testFalcon040Profile()** (21 connections) — `tests/selftest_logic.cpp`
- **Audio** (21 connections) — `docs/IMPLEMENTED.md`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **testNova()** (19 connections) — `tests/nova_logic.cpp`
- **.read32()** (18 connections) — `src/core/Bus.hpp`
- **.setDateTime()** (18 connections) — `src/io/Rtc.hpp`
- **testFalconScsi()** (18 connections) — `tests/falcon_scsi_logic.cpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **testMidiZones()** (17 connections) — `tests/selftest_logic.cpp`
- *... and 139 more nodes in this community*

## Relationships

- [Community 592](Community_592.md) (145 shared connections)
- [Community 405](Community_405.md) (81 shared connections)
- [Community 10](Community_10.md) (48 shared connections)
- [Community 20](Community_20.md) (48 shared connections)
- [Community 757](Community_757.md) (40 shared connections)
- [Community 175](Community_175.md) (33 shared connections)
- [Community 28](Community_28.md) (30 shared connections)
- [Community 292](Community_292.md) (28 shared connections)
- [Community 27](Community_27.md) (24 shared connections)
- [Community 177](Community_177.md) (22 shared connections)
- [Community 14](Community_14.md) (20 shared connections)
- [Community 13](Community_13.md) (20 shared connections)

## Source Files

- `docs/IMPLEMENTED.md`
- `src/audio/MidiInHost.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Mfp.hpp`
- `src/io/Rtc.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/blitter_share_gap_logic.cpp`
- `tests/bus_mmio_mirror_logic.cpp`
- `tests/crossbar_logic.cpp`
- `tests/dmasound_mmio_state_logic.cpp`
- `tests/falcon_blitter_cpu030_logic.cpp`
- `tests/falcon_nvram_logic.cpp`
- `tests/falcon_scsi_logic.cpp`
- `tests/gemdos_dta_reuse_logic.cpp`
- `tests/ikbd_clock_rate_logic.cpp`

## Audit Trail

- EXTRACTED: 554 (39%)
- INFERRED: 880 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*