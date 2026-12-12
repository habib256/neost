# Community 95

> 91 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **FalconIde::reschedule()** (4 connections) — `src/io/FalconIde.cpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.runBlitterTo()** (4 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (3 connections) — `docs/PERFORMANCE.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.peekNextDue()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- **Callback** (2 connections)
- **endSlice_** (2 connections) — `src/core/Scheduler.hpp`
- **liveClock_** (2 connections) — `src/core/Scheduler.hpp`
- **rollCb_** (2 connections) — `src/core/Scheduler.hpp`
- *... and 66 more nodes in this community*

## Relationships

- [Community 87](Community_87.md) (26 shared connections)
- [Community 6](Community_6.md) (21 shared connections)
- [Community 7](Community_7.md) (11 shared connections)
- [Community 214](Community_214.md) (8 shared connections)
- [Community 13](Community_13.md) (6 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 64](Community_64.md) (4 shared connections)
- [Community 25](Community_25.md) (4 shared connections)
- [Community 85](Community_85.md) (4 shared connections)
- [Community 163](Community_163.md) (3 shared connections)
- [Community 117](Community_117.md) (3 shared connections)
- [Community 10](Community_10.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/io/FalconIde.cpp`

## Audit Trail

- EXTRACTED: 138 (65%)
- INFERRED: 74 (35%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*