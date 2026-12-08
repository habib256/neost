# Community 37

> 83 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **Blitter.cpp** (31 connections) — `src/core/Blitter.cpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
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
- *... and 58 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (18 shared connections)
- [Community 27](Community_27.md) (12 shared connections)
- [Community 248](Community_248.md) (8 shared connections)
- [Community 653](Community_653.md) (7 shared connections)
- [Community 44](Community_44.md) (7 shared connections)
- [Community 14](Community_14.md) (7 shared connections)
- [Community 230](Community_230.md) (6 shared connections)
- [Community 12](Community_12.md) (4 shared connections)
- [Community 327](Community_327.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 10](Community_10.md) (3 shared connections)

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
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 147 (50%)
- INFERRED: 145 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*