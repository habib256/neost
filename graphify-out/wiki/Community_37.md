# Community 37

> 78 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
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
- **.rollFrameInInstruction_()** (6 connections) — `src/core/Machine.hpp`
- **.program()** (6 connections) — `tests/selftest_logic.cpp`
- **.configureCopy()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- *... and 53 more nodes in this community*

## Relationships

- [Community 553](Community_553.md) (22 shared connections)
- [Community 6](Community_6.md) (16 shared connections)
- [Community 27](Community_27.md) (11 shared connections)
- [Community 230](Community_230.md) (9 shared connections)
- [Community 14](Community_14.md) (8 shared connections)
- [Community 61](Community_61.md) (6 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 627](Community_627.md) (5 shared connections)
- [Community 154](Community_154.md) (4 shared connections)
- [Community 127](Community_127.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 121 (45%)
- INFERRED: 145 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*