# Community 234

> 60 nodes

## Key Concepts

- **.hardReset()** (53 connections) — `src/core/Machine.hpp`
- **.reset()** (52 connections) — `src/core/Machine.hpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **PsgAdcTap** (21 connections) — `src/core/PsgAdcTap.hpp`
- **.reset()** (13 connections) — `src/core/Blitter.hpp`
- **stepTimes()** (11 connections) — `tests/bus030_logic.cpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **testBus030Cycles()** (10 connections) — `tests/bus030_logic.cpp`
- **.setMegaSteSpeed()** (9 connections) — `src/core/Cpu68k.hpp`
- **romWith()** (9 connections) — `tests/bus030_logic.cpp`
- **testFalconFieaCache()** (9 connections) — `tests/bus030_logic.cpp`
- **testFalconFullFormatCache()** (9 connections) — `tests/bus030_logic.cpp`
- **testFalconOperands()** (9 connections) — `tests/bus030_logic.cpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (9 connections) — `docs/IMPLEMENTED.md`
- **testFalcon()** (8 connections) — `tests/bus030_logic.cpp`
- **testFalconCacheCase()** (8 connections) — `tests/bus030_logic.cpp`
- **testTt()** (8 connections) — `tests/bus030_logic.cpp`
- **expect()** (7 connections) — `tests/bus030_logic.cpp`
- **.megaSteReset()** (6 connections) — `src/core/Bus.hpp`
- **.write()** (6 connections) — `src/core/PsgAdcTap.hpp`
- **.debugBreakHit()** (5 connections) — `src/core/Machine.hpp`
- **.advance()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **.reset()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 35 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (28 shared connections)
- [Community 6](Community_6.md) (12 shared connections)
- [Community 14](Community_14.md) (12 shared connections)
- [Community 27](Community_27.md) (12 shared connections)
- [Community 452](Community_452.md) (10 shared connections)
- [Community 69](Community_69.md) (8 shared connections)
- [Community 163](Community_163.md) (7 shared connections)
- [Community 37](Community_37.md) (6 shared connections)
- [Community 230](Community_230.md) (6 shared connections)
- [Community 133](Community_133.md) (6 shared connections)
- [Community 140](Community_140.md) (5 shared connections)
- [Community 25](Community_25.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `extern/moira/NEOST_VENDOR.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/io/Dsp56001.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`
- `tests/bus030_logic.cpp`

## Audit Trail

- EXTRACTED: 116 (39%)
- INFERRED: 179 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*