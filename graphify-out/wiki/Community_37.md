# Community 37

> 55 nodes

## Key Concepts

- **Blitter** (64 connections) — `src/core/Blitter.hpp`
- **.reset()** (13 connections) — `src/core/Blitter.hpp`
- **.write8()** (9 connections) — `src/core/Blitter.hpp`
- **.setBlitterLine()** (9 connections) — `src/io/Mfp.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.write16()** (7 connections) — `src/core/Blitter.hpp`
- **.write32()** (7 connections) — `src/core/Blitter.hpp`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- **.configureCopy()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- **regWriteMask()** (6 connections) — `src/core/Blitter.cpp`
- **.read8()** (5 connections) — `src/core/Blitter.hpp`
- **Blitter::pauseTransfer()** (5 connections) — `src/core/Blitter.cpp`
- **Bus** (4 connections) — `src/core/Blitter.hpp`
- **.clearPreStartWindow()** (4 connections) — `src/core/Blitter.hpp`
- **Blitter::finishTransfer()** (4 connections) — `src/core/Blitter.cpp`
- **.setScheduler()** (4 connections) — `src/core/Blitter.hpp`
- **.falconBusControl()** (4 connections) — `src/core/Bus.hpp`
- **.pauseTransfer()** (3 connections) — `src/core/Blitter.hpp`
- **.rdBlitter()** (3 connections) — `src/core/Bus.hpp`
- **.wrBlitter()** (3 connections) — `src/core/Bus.hpp`
- **Blitter::accessCycles()** (3 connections) — `src/core/Blitter.cpp`
- **1. Masques d'adresse 24 bits** (3 connections) — `docs/HYPOTHESES_ST.md`
- **.Blitter()** (2 connections) — `src/core/Blitter.hpp`
- *... and 30 more nodes in this community*

## Relationships

- [Community 71](Community_71.md) (20 shared connections)
- [Community 293](Community_293.md) (13 shared connections)
- [Community 36](Community_36.md) (6 shared connections)
- [Community 607](Community_607.md) (5 shared connections)
- [Community 553](Community_553.md) (4 shared connections)
- [Community 230](Community_230.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 442](Community_442.md) (2 shared connections)
- [Community 296](Community_296.md) (2 shared connections)
- [Community 127](Community_127.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/io/Mfp.hpp`
- `tests/blitter_rmw_logic.cpp`

## Audit Trail

- EXTRACTED: 96 (62%)
- INFERRED: 59 (38%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*