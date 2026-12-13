# Community 71

> 110 nodes

## Key Concepts

- **Blitter** (65 connections) — `src/core/Blitter.hpp`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.runSlice()** (6 connections) — `src/core/Blitter.hpp`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- **.setScheduler()** (6 connections) — `src/core/Cpu68k.hpp`
- **.configureCopy()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- *... and 85 more nodes in this community*

## Relationships

- [Community 405](Community_405.md) (22 shared connections)
- [Community 6](Community_6.md) (16 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 9](Community_9.md) (12 shared connections)
- [Community 451](Community_451.md) (10 shared connections)
- [Community 25](Community_25.md) (5 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 24](Community_24.md) (4 shared connections)
- [Community 733](Community_733.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/io/Fdc.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 164 (54%)
- INFERRED: 141 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*