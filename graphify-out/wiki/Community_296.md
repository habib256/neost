# Community 296

> 50 nodes

## Key Concepts

- **.reset()** (56 connections) — `src/core/Machine.hpp`
- **.hardReset()** (55 connections) — `src/core/Machine.hpp`
- **.reconfigure()** (52 connections) — `src/core/Machine.hpp`
- **App::applyConfig()** (42 connections) — `src/gui/App.cpp`
- **.run()** (33 connections) — `src/core/Cpu68k.hpp`
- **testFalcon040Profile()** (19 connections) — `tests/selftest_logic.cpp`
- **Scu** (17 connections) — `src/io/Scu.hpp`
- **.read32()** (17 connections) — `src/core/Bus.hpp`
- **.ttRtc()** (15 connections) — `src/core/Bus.hpp`
- **testDataCycle030()** (15 connections) — `tests/selftest_logic.cpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **testTtCback()** (13 connections) — `tests/tt_ciin_logic.cpp`
- **testCoreChecksumWitness()** (12 connections) — `tests/selftest_logic.cpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (11 connections) — `docs/IMPLEMENTED.md`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **.setBreakpoint()** (10 connections) — `src/core/Cpu68k.hpp`
- **testTtCiin()** (10 connections) — `tests/tt_ciin_logic.cpp`
- **.setMegaSteSpeed()** (9 connections) — `src/core/Cpu68k.hpp`
- **Cœur & boot** (7 connections) — `docs/IMPLEMENTED.md`
- **testPsgOddWrite()** (6 connections) — `tests/psg_odd_write_logic.cpp`
- **.wrMsteCtl()** (5 connections) — `src/core/Bus.hpp`
- **.setFalconCpu()** (5 connections) — `src/core/Cpu68k.hpp`
- **.megaSteReset()** (5 connections) — `src/core/Bus.hpp`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 25 more nodes in this community*

## Relationships

- [Community 27](Community_27.md) (34 shared connections)
- [Community 10](Community_10.md) (31 shared connections)
- [Community 6](Community_6.md) (22 shared connections)
- [Community 653](Community_653.md) (18 shared connections)
- [Community 230](Community_230.md) (17 shared connections)
- [Community 14](Community_14.md) (14 shared connections)
- [Community 153](Community_153.md) (14 shared connections)
- [Community 460](Community_460.md) (11 shared connections)
- [Community 136](Community_136.md) (10 shared connections)
- [Community 37](Community_37.md) (9 shared connections)
- [Community 627](Community_627.md) (9 shared connections)
- [Community 26](Community_26.md) (9 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `extern/moira/Moira/Moira.h`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.hpp`
- `src/gui/App.cpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`
- `tests/psg_odd_write_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/tt_ciin_logic.cpp`

## Audit Trail

- EXTRACTED: 104 (24%)
- INFERRED: 329 (76%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*