# Community 118

> 41 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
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
- **SRC_COUNT** (2 connections) — `src/core/Scheduler.hpp`
- **.Scheduler()** (1 connections) — `src/core/Scheduler.hpp`
- **array** (1 connections)
- **armed_** (1 connections) — `src/core/Scheduler.hpp`
- **cb_** (1 connections) — `src/core/Scheduler.hpp`
- *... and 16 more nodes in this community*

## Relationships

- [Community 214](Community_214.md) (21 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 213](Community_213.md) (5 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 95](Community_95.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 163](Community_163.md) (2 shared connections)
- [Community 475](Community_475.md) (1 shared connections)
- [Community 243](Community_243.md) (1 shared connections)
- [Community 176](Community_176.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 83 (79%)
- INFERRED: 22 (21%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*