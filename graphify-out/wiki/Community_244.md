# Community 244

> 107 nodes

## Key Concepts

- **Blitter** (64 connections) — `src/core/Blitter.hpp`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **.addBusWaitCycles()** (16 connections) — `src/core/Cpu68k.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Blitter — refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (12 connections) — `docs/archive/CHANGELOG_0.6.md`
- **8. Blitter — `Blitter.cpp` ↔ `blitter.c`** (12 connections) — `docs/HATARI_MAPPING.md`
- **.readWord()** (10 connections) — `src/core/Blitter.hpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.accessCycles()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::onSlice()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **regWriteMask()** (8 connections) — `src/core/Blitter.cpp`
- **Blitter — écarts voulus (ne pas réaligner)** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.runSlice()** (7 connections) — `src/core/Blitter.hpp`
- **.peripheralReset()** (7 connections) — `src/core/Bus.hpp`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- *... and 82 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (21 shared connections)
- [Community 757](Community_757.md) (18 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 20](Community_20.md) (12 shared connections)
- [Community 505](Community_505.md) (7 shared connections)
- [Community 899](Community_899.md) (6 shared connections)
- [Community 12](Community_12.md) (6 shared connections)
- [Community 61](Community_61.md) (5 shared connections)
- [Community 38](Community_38.md) (5 shared connections)
- [Community 629](Community_629.md) (4 shared connections)
- [Community 292](Community_292.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/HATARI_MEGASTE_AUDIT.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `docs/archive/CHANGELOG_0.6.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 165 (52%)
- INFERRED: 154 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*