# Community 71

> 86 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **.addBusWaitCycles()** (15 connections) — `src/core/Cpu68k.hpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **8. Blitter (blitter.c)** (10 connections) — `docs/HATARI_MAPPING.md`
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
- *... and 61 more nodes in this community*

## Relationships

- [Community 405](Community_405.md) (25 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 14](Community_14.md) (10 shared connections)
- [Community 20](Community_20.md) (9 shared connections)
- [Community 605](Community_605.md) (9 shared connections)
- [Community 95](Community_95.md) (6 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 102](Community_102.md) (3 shared connections)
- [Community 314](Community_314.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/io/Fdc.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 135 (45%)
- INFERRED: 164 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*