# Community 95

> 90 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (14 connections) — `DEV.md`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (7 connections) — `CHANGELOG.md`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **function** (5 connections)
- **cpuHzInt()** (4 connections) — `src/core/Pacing.hpp`
- **.rollFrameInInstruction_()** (3 connections) — `src/core/Machine.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **busHzExact()** (3 connections) — `src/core/Pacing.hpp`
- **.lastRunFrames()** (2 connections) — `src/core/Machine.hpp`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.peekNextDue()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- **Callback** (2 connections)
- **endSlice_** (2 connections) — `src/core/Scheduler.hpp`
- **liveClock_** (2 connections) — `src/core/Scheduler.hpp`
- **rollCb_** (2 connections) — `src/core/Scheduler.hpp`
- **SRC_COUNT** (2 connections) — `src/core/Scheduler.hpp`
- *... and 65 more nodes in this community*

## Relationships

- [Community 472](Community_472.md) (23 shared connections)
- [Community 6](Community_6.md) (12 shared connections)
- [Community 451](Community_451.md) (6 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 24](Community_24.md) (3 shared connections)
- [Community 349](Community_349.md) (3 shared connections)
- [Community 163](Community_163.md) (2 shared connections)
- [Community 183](Community_183.md) (2 shared connections)
- [Community 405](Community_405.md) (2 shared connections)
- [Community 410](Community_410.md) (1 shared connections)
- [Community 47](Community_47.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CPU_SWAP_GATE.md`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 135 (80%)
- INFERRED: 34 (20%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*