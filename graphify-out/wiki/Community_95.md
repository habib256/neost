# Community 95

> 80 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **Abort** (3 connections) — `src/core/EmuFiber.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Blit HOG : la trame continue, l'hôte reprend la main (2026-11-11)** (3 connections) — `CHANGELOG.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.peekNextDue()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- **Callback** (2 connections)
- **endSlice_** (2 connections) — `src/core/Scheduler.hpp`
- **liveClock_** (2 connections) — `src/core/Scheduler.hpp`
- **rollCb_** (2 connections) — `src/core/Scheduler.hpp`
- **SRC_COUNT** (2 connections) — `src/core/Scheduler.hpp`
- **.Scheduler()** (1 connections) — `src/core/Scheduler.hpp`
- **array** (1 connections)
- **armed_** (1 connections) — `src/core/Scheduler.hpp`
- **cb_** (1 connections) — `src/core/Scheduler.hpp`
- **dispatchBegin_** (1 connections) — `src/core/Scheduler.hpp`
- **dispatchDepth_** (1 connections) — `src/core/Scheduler.hpp`
- **dispatchEnd_** (1 connections) — `src/core/Scheduler.hpp`
- *... and 55 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (16 shared connections)
- [Community 230](Community_230.md) (11 shared connections)
- [Community 451](Community_451.md) (6 shared connections)
- [Community 472](Community_472.md) (4 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 163](Community_163.md) (2 shared connections)
- [Community 405](Community_405.md) (1 shared connections)
- [Community 59](Community_59.md) (1 shared connections)
- [Community 360](Community_360.md) (1 shared connections)
- [Community 128](Community_128.md) (1 shared connections)
- [Community 24](Community_24.md) (1 shared connections)
- [Community 130](Community_130.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `src/core/EmuFiber.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 121 (89%)
- INFERRED: 15 (11%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*