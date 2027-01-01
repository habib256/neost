# Community 38

> 87 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (10 connections) — `src/core/Scheduler.hpp`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.runBlitterTo()** (4 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (4 connections) — `src/core/Scheduler.hpp`
- **Abort** (3 connections) — `src/core/EmuFiber.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Blit HOG : la trame continue, l'hôte reprend la main (2026-11-11)** (3 connections) — `docs/archive/CHANGELOG_0.6.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.peekNextDue()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- **Callback** (2 connections)
- **endSlice_** (2 connections) — `src/core/Scheduler.hpp`
- **liveClock_** (2 connections) — `src/core/Scheduler.hpp`
- **rollCb_** (2 connections) — `src/core/Scheduler.hpp`
- **SRC_COUNT** (2 connections) — `src/core/Scheduler.hpp`
- **A42 soldé : l'élection de l'IRQ MFP voit enfin tout le lot de dispatch (2026-09-03)** (2 connections) — `docs/archive/CHANGELOG_0.6.md`
- **.Scheduler()** (1 connections) — `src/core/Scheduler.hpp`
- **array** (1 connections)
- **armed_** (1 connections) — `src/core/Scheduler.hpp`
- *... and 62 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (15 shared connections)
- [Community 505](Community_505.md) (13 shared connections)
- [Community 52](Community_52.md) (6 shared connections)
- [Community 244](Community_244.md) (4 shared connections)
- [Community 822](Community_822.md) (3 shared connections)
- [Community 200](Community_200.md) (2 shared connections)
- [Community 36](Community_36.md) (2 shared connections)
- [Community 899](Community_899.md) (1 shared connections)
- [Community 65](Community_65.md) (1 shared connections)
- [Community 541](Community_541.md) (1 shared connections)
- [Community 114](Community_114.md) (1 shared connections)
- [Community 163](Community_163.md) (1 shared connections)

## Source Files

- `docs/CPU_SWAP_GATE.md`
- `docs/archive/CHANGELOG_0.6.md`
- `src/core/EmuFiber.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 127 (86%)
- INFERRED: 20 (14%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*