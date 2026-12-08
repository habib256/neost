# Community 248

> 50 nodes

## Key Concepts

- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.reset()** (56 connections) — `src/core/Machine.hpp`
- **.hardReset()** (55 connections) — `src/core/Machine.hpp`
- **.run()** (33 connections) — `src/core/Cpu68k.hpp`
- **.loadStateBody_()** (21 connections) — `src/core/Machine.hpp`
- **.saveState()** (21 connections) — `src/core/Machine.hpp`
- **.loadState()** (19 connections) — `src/core/Machine.hpp`
- **testFalcon040Profile()** (19 connections) — `tests/selftest_logic.cpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **.read32()** (17 connections) — `src/core/Bus.hpp`
- **Frontend & outillage** (17 connections) — `docs/IMPLEMENTED.md`
- **.ttRtc()** (15 connections) — `src/core/Bus.hpp`
- **testHostileStates()** (15 connections) — `tests/dsp56001_logic.cpp`
- **testDataCycle030()** (15 connections) — `tests/selftest_logic.cpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- **.setTtRamSize()** (13 connections) — `src/core/Machine.hpp`
- **testTtCback()** (13 connections) — `tests/tt_ciin_logic.cpp`
- **.falconNvram()** (12 connections) — `src/core/Bus.hpp`
- **testCoreChecksumWitness()** (12 connections) — `tests/selftest_logic.cpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (11 connections) — `docs/IMPLEMENTED.md`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **.setBreakpoint()** (10 connections) — `src/core/Cpu68k.hpp`
- **.abortParked_()** (10 connections) — `src/core/Machine.hpp`
- **testTtCiin()** (10 connections) — `tests/tt_ciin_logic.cpp`
- **.setMegaSteSpeed()** (9 connections) — `src/core/Cpu68k.hpp`
- *... and 25 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (41 shared connections)
- [Community 38](Community_38.md) (32 shared connections)
- [Community 230](Community_230.md) (25 shared connections)
- [Community 27](Community_27.md) (25 shared connections)
- [Community 175](Community_175.md) (15 shared connections)
- [Community 14](Community_14.md) (11 shared connections)
- [Community 6](Community_6.md) (11 shared connections)
- [Community 587](Community_587.md) (11 shared connections)
- [Community 34](Community_34.md) (10 shared connections)
- [Community 653](Community_653.md) (10 shared connections)
- [Community 214](Community_214.md) (9 shared connections)
- [Community 87](Community_87.md) (9 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/core/StateArchive.hpp`
- `src/gui/App.cpp`
- `src/io/JoystickInput.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/dsp56001_logic.cpp`
- `tests/psg_odd_write_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/tt_ciin_logic.cpp`

## Audit Trail

- EXTRACTED: 130 (25%)
- INFERRED: 383 (75%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*