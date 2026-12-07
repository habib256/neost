# Community 37

> 115 nodes

## Key Concepts

- **Blitter** (64 connections) — `src/core/Blitter.hpp`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.MegaSteRig()** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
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
- *... and 90 more nodes in this community*

## Relationships

- [Community 359](Community_359.md) (26 shared connections)
- [Community 6](Community_6.md) (20 shared connections)
- [Community 27](Community_27.md) (19 shared connections)
- [Community 230](Community_230.md) (8 shared connections)
- [Community 14](Community_14.md) (7 shared connections)
- [Community 292](Community_292.md) (6 shared connections)
- [Community 402](Community_402.md) (6 shared connections)
- [Community 46](Community_46.md) (5 shared connections)
- [Community 176](Community_176.md) (5 shared connections)
- [Community 170](Community_170.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 360](Community_360.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Scheduler.hpp`
- `tests/blitter_rmw_logic.cpp`

## Audit Trail

- EXTRACTED: 181 (55%)
- INFERRED: 150 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*