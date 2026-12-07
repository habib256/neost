# Community 54

> 41 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **Mfp::updateTimers()** (5 connections) — `src/io/Mfp.cpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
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
- **array** (1 connections)
- **armed_** (1 connections) — `src/core/Scheduler.hpp`
- **cb_** (1 connections) — `src/core/Scheduler.hpp`
- *... and 16 more nodes in this community*

## Relationships

- [Community 327](Community_327.md) (15 shared connections)
- [Community 23](Community_23.md) (11 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 46](Community_46.md) (5 shared connections)
- [Community 37](Community_37.md) (5 shared connections)
- [Community 170](Community_170.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 44](Community_44.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 7](Community_7.md) (1 shared connections)
- [Community 359](Community_359.md) (1 shared connections)
- [Community 160](Community_160.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Scheduler.hpp`
- `src/io/Mfp.cpp`

## Audit Trail

- EXTRACTED: 85 (79%)
- INFERRED: 22 (21%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*