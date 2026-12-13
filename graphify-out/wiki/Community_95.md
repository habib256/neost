# Community 95

> 90 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.beginFrame_()** (5 connections) — `src/core/Machine.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.runBlitterTo()** (4 connections) — `src/core/Scheduler.hpp`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Reset à chaud : la trame reste sur la grille du bus (2026-11-13)** (3 connections) — `CHANGELOG.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.peekNextDue()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- **Callback** (2 connections)
- **endSlice_** (2 connections) — `src/core/Scheduler.hpp`
- **liveClock_** (2 connections) — `src/core/Scheduler.hpp`
- **rollCb_** (2 connections) — `src/core/Scheduler.hpp`
- **SRC_COUNT** (2 connections) — `src/core/Scheduler.hpp`
- **A42 soldé : l'élection de l'IRQ MFP voit enfin tout le lot de dispatch (2026-09-03)** (2 connections) — `CHANGELOG.md`
- *... and 65 more nodes in this community*

## Relationships

- [Community 87](Community_87.md) (20 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 214](Community_214.md) (6 shared connections)
- [Community 58](Community_58.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 117](Community_117.md) (3 shared connections)
- [Community 179](Community_179.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 475](Community_475.md) (1 shared connections)
- [Community 176](Community_176.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 137 (84%)
- INFERRED: 26 (16%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*