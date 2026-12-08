# Community 464

> 40 nodes

## Key Concepts

- **testTosImageLoad()** (64 connections) — `tests/selftest_logic.cpp`
- **.reset()** (56 connections) — `src/core/Machine.hpp`
- **.hardReset()** (55 connections) — `src/core/Machine.hpp`
- **.run()** (33 connections) — `src/core/Cpu68k.hpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `CHANGELOG.md`
- **.read32()** (17 connections) — `src/core/Bus.hpp`
- **testDataCycle030()** (15 connections) — `tests/selftest_logic.cpp`
- **testDataCycleNested030()** (15 connections) — `tests/selftest_logic.cpp`
- **testTtCback()** (13 connections) — `tests/tt_ciin_logic.cpp`
- **testCoreChecksumWitness()** (12 connections) — `tests/selftest_logic.cpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (11 connections) — `docs/IMPLEMENTED.md`
- **CartDevice** (10 connections) — `src/core/CartDevice.hpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **.setBreakpoint()** (10 connections) — `src/core/Cpu68k.hpp`
- **testTtCiin()** (10 connections) — `tests/tt_ciin_logic.cpp`
- **.setMegaSteSpeed()** (9 connections) — `src/core/Cpu68k.hpp`
- **.loadCart()** (6 connections) — `src/core/Bus.hpp`
- **.addCartDevice()** (6 connections) — `src/core/Bus.hpp`
- **.refreshUds()** (6 connections) — `src/core/Bus.hpp`
- **.removeCartDevice()** (6 connections) — `src/core/Bus.hpp`
- **testPsgOddWrite()** (6 connections) — `tests/psg_odd_write_logic.cpp`
- **.wrMsteCtl()** (5 connections) — `src/core/Bus.hpp`
- **.execute()** (5 connections) — `tests/fdc_timing_logic.cpp`
- **.megaSteReset()** (5 connections) — `src/core/Bus.hpp`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 15 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (34 shared connections)
- [Community 230](Community_230.md) (25 shared connections)
- [Community 653](Community_653.md) (25 shared connections)
- [Community 27](Community_27.md) (24 shared connections)
- [Community 10](Community_10.md) (24 shared connections)
- [Community 6](Community_6.md) (15 shared connections)
- [Community 87](Community_87.md) (12 shared connections)
- [Community 93](Community_93.md) (10 shared connections)
- [Community 627](Community_627.md) (8 shared connections)
- [Community 402](Community_402.md) (6 shared connections)
- [Community 296](Community_296.md) (6 shared connections)
- [Community 243](Community_243.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/CartDevice.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`
- `tests/fdc_timing_logic.cpp`
- `tests/psg_odd_write_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/tt_ciin_logic.cpp`

## Audit Trail

- EXTRACTED: 80 (21%)
- INFERRED: 296 (79%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*