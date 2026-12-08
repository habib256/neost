# Community 438

> 65 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **Passes d'audit et chasses aux bugs** (10 connections) — `docs/IMPLEMENTED.md`
- **DmaEvent** (9 connections) — `src/core/DmaSound.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **Cœur & boot** (7 connections) — `docs/IMPLEMENTED.md`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **.rollFrameInInstruction_()** (6 connections) — `src/core/Machine.hpp`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **function** (5 connections)
- **.disassemble()** (4 connections) — `extern/moira/Moira/Moira.h`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **Blitter** (4 connections) — `docs/IMPLEMENTED.md`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **.endTimeslice()** (3 connections) — `src/core/Cpu68k.hpp`
- *... and 40 more nodes in this community*

## Relationships

- [Community 627](Community_627.md) (27 shared connections)
- [Community 6](Community_6.md) (23 shared connections)
- [Community 10](Community_10.md) (16 shared connections)
- [Community 37](Community_37.md) (6 shared connections)
- [Community 653](Community_653.md) (5 shared connections)
- [Community 632](Community_632.md) (4 shared connections)
- [Community 32](Community_32.md) (3 shared connections)
- [Community 174](Community_174.md) (3 shared connections)
- [Community 79](Community_79.md) (3 shared connections)
- [Community 170](Community_170.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/IMPLEMENTED.md`
- `docs/PERFORMANCE.md`
- `extern/moira/Moira/Moira.h`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 132 (63%)
- INFERRED: 76 (37%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*