# Community 170

> 89 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **Abort** (3 connections) — `src/core/EmuFiber.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Blit HOG : la trame continue, l'hôte reprend la main (2026-11-11)** (3 connections) — `CHANGELOG.md`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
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
- *... and 64 more nodes in this community*

## Relationships

- [Community 627](Community_627.md) (25 shared connections)
- [Community 6](Community_6.md) (12 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 37](Community_37.md) (4 shared connections)
- [Community 59](Community_59.md) (3 shared connections)
- [Community 632](Community_632.md) (3 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 460](Community_460.md) (1 shared connections)
- [Community 133](Community_133.md) (1 shared connections)
- [Community 298](Community_298.md) (1 shared connections)
- [Community 163](Community_163.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/PERFORMANCE.md`
- `src/core/EmuFiber.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 136 (84%)
- INFERRED: 26 (16%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*