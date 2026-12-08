# Community 37

> 81 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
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
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.runSlice()** (6 connections) — `src/core/Blitter.hpp`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- **.peripheralReset()** (6 connections) — `src/core/Bus.hpp`
- **.rollFrameInInstruction_()** (6 connections) — `src/core/Machine.hpp`
- **.program()** (6 connections) — `tests/selftest_logic.cpp`
- *... and 56 more nodes in this community*

## Relationships

- [Community 442](Community_442.md) (23 shared connections)
- [Community 25](Community_25.md) (12 shared connections)
- [Community 27](Community_27.md) (10 shared connections)
- [Community 100](Community_100.md) (8 shared connections)
- [Community 627](Community_627.md) (6 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 230](Community_230.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 653](Community_653.md) (5 shared connections)
- [Community 464](Community_464.md) (4 shared connections)
- [Community 321](Community_321.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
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

- EXTRACTED: 125 (47%)
- INFERRED: 143 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*