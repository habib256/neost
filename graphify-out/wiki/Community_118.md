# Community 118

> 42 nodes

## Key Concepts

- **.reset()** (57 connections) — `src/core/Machine.hpp`
- **.hardReset()** (56 connections) — `src/core/Machine.hpp`
- **.run()** (33 connections) — `src/core/Cpu68k.hpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `CHANGELOG.md`
- **.read32()** (17 connections) — `src/core/Bus.hpp`
- **testDataCycle030()** (15 connections) — `tests/selftest_logic.cpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **testTtCback()** (13 connections) — `tests/tt_ciin_logic.cpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **testCoreChecksumWitness()** (12 connections) — `tests/selftest_logic.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (11 connections) — `docs/IMPLEMENTED.md`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **.setBreakpoint()** (10 connections) — `src/core/Cpu68k.hpp`
- **testTtCiin()** (10 connections) — `tests/tt_ciin_logic.cpp`
- **.setMegaSteSpeed()** (9 connections) — `src/core/Cpu68k.hpp`
- **.reset()** (9 connections) — `src/core/DmaSound.hpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **.reset()** (6 connections) — `src/io/Fpu.hpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **.step()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- **testPsgOddWrite()** (6 connections) — `tests/psg_odd_write_logic.cpp`
- **.wrMsteCtl()** (5 connections) — `src/core/Bus.hpp`
- **.megaSteReset()** (5 connections) — `src/core/Bus.hpp`
- *... and 17 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (34 shared connections)
- [Community 27](Community_27.md) (26 shared connections)
- [Community 230](Community_230.md) (18 shared connections)
- [Community 18](Community_18.md) (17 shared connections)
- [Community 653](Community_653.md) (15 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 14](Community_14.md) (10 shared connections)
- [Community 460](Community_460.md) (8 shared connections)
- [Community 37](Community_37.md) (7 shared connections)
- [Community 627](Community_627.md) (7 shared connections)
- [Community 447](Community_447.md) (6 shared connections)
- [Community 179](Community_179.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.hpp`
- `src/io/Fpu.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/psg_odd_write_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/tt_ciin_logic.cpp`

## Audit Trail

- EXTRACTED: 85 (24%)
- INFERRED: 273 (76%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*