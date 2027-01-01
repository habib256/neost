# Community 244

> 73 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.noteCpuBusAccess()** (12 connections) — `src/core/Blitter.hpp`
- **.MegaSteRig()** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (9 connections) — `src/core/Blitter.cpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.accessCycles()** (8 connections) — `src/core/Blitter.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **.falconBusControl()** (7 connections) — `src/core/Bus.hpp`
- **serialLoopbackSelfTest()** (7 connections) — `src/headless/main_headless.cpp`
- **.runSlice()** (6 connections) — `src/core/Blitter.hpp`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- **.configureCopy()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **regWriteMask()** (6 connections) — `src/core/Blitter.cpp`
- **8. Blitter — `Blitter.cpp` ↔ `blitter.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 48 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (18 shared connections)
- [Community 757](Community_757.md) (18 shared connections)
- [Community 505](Community_505.md) (13 shared connections)
- [Community 27](Community_27.md) (11 shared connections)
- [Community 20](Community_20.md) (11 shared connections)
- [Community 12](Community_12.md) (6 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 587](Community_587.md) (5 shared connections)
- [Community 906](Community_906.md) (3 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 676](Community_676.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/BUS_FALCON_MESURES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Scheduler.hpp`
- `src/headless/main_headless.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 116 (47%)
- INFERRED: 130 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*