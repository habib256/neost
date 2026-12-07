# Community 37

> 85 nodes

## Key Concepts

- **Blitter** (64 connections) — `src/core/Blitter.hpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **.reset()** (13 connections) — `src/core/Blitter.hpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.write8()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (8 connections) — `CHANGELOG.md`
- **.write16()** (7 connections) — `src/core/Blitter.hpp`
- **.write32()** (7 connections) — `src/core/Blitter.hpp`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.runSlice()** (6 connections) — `src/core/Blitter.hpp`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- **.configureCopy()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- *... and 60 more nodes in this community*

## Relationships

- [Community 129](Community_129.md) (21 shared connections)
- [Community 27](Community_27.md) (11 shared connections)
- [Community 359](Community_359.md) (7 shared connections)
- [Community 23](Community_23.md) (7 shared connections)
- [Community 176](Community_176.md) (7 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 88](Community_88.md) (5 shared connections)
- [Community 230](Community_230.md) (5 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 160](Community_160.md) (4 shared connections)
- [Community 12](Community_12.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.hpp`
- `tests/blitter_rmw_logic.cpp`

## Audit Trail

- EXTRACTED: 131 (49%)
- INFERRED: 137 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*