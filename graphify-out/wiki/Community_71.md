# Community 71

> 82 nodes

## Key Concepts

- **Blitter** (65 connections) — `src/core/Blitter.hpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **BlitRig** (11 connections) — `tests/selftest_logic.cpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (9 connections) — `CHANGELOG.md`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **serialLoopbackSelfTest()** (7 connections) — `src/headless/main_headless.cpp`
- **.runSlice()** (6 connections) — `src/core/Blitter.hpp`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- **.program()** (6 connections) — `tests/selftest_logic.cpp`
- **.configureCopy()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (6 connections) — `CHANGELOG.md`
- **8. Blitter — `Blitter.cpp` ↔ `blitter.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.read8()** (5 connections) — `src/core/Blitter.hpp`
- *... and 57 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (20 shared connections)
- [Community 319](Community_319.md) (16 shared connections)
- [Community 9](Community_9.md) (10 shared connections)
- [Community 27](Community_27.md) (9 shared connections)
- [Community 230](Community_230.md) (8 shared connections)
- [Community 451](Community_451.md) (7 shared connections)
- [Community 182](Community_182.md) (4 shared connections)
- [Community 436](Community_436.md) (4 shared connections)
- [Community 557](Community_557.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 12](Community_12.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Scheduler.hpp`
- `src/headless/main_headless.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 129 (52%)
- INFERRED: 118 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*