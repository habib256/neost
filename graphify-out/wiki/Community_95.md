# Community 95

> 96 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **Rig** (11 connections) — `tests/dmasound_microwire_timing_logic.cpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.rollFrameInInstruction_()** (3 connections) — `src/core/Machine.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **.start()** (2 connections) — `tests/dmasound_microwire_timing_logic.cpp`
- **.due()** (2 connections) — `tests/dmasound_microwire_timing_logic.cpp`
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
- **.Scheduler()** (1 connections) — `src/core/Scheduler.hpp`
- *... and 71 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (18 shared connections)
- [Community 472](Community_472.md) (13 shared connections)
- [Community 670](Community_670.md) (7 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 405](Community_405.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 24](Community_24.md) (2 shared connections)
- [Community 163](Community_163.md) (2 shared connections)
- [Community 9](Community_9.md) (1 shared connections)
- [Community 140](Community_140.md) (1 shared connections)
- [Community 186](Community_186.md) (1 shared connections)
- [Community 128](Community_128.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `tests/dmasound_microwire_timing_logic.cpp`

## Audit Trail

- EXTRACTED: 137 (86%)
- INFERRED: 22 (14%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*