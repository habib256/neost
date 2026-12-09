# Community 627

> 91 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.advanceMicrowire()** (7 connections) — `src/core/DmaSound.hpp`
- **DmaSound::catchUpMicrowire()** (6 connections) — `src/core/DmaSound.cpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.runBlitterTo()** (4 connections) — `src/core/Scheduler.hpp`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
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
- *... and 66 more nodes in this community*

## Relationships

- [Community 653](Community_653.md) (30 shared connections)
- [Community 6](Community_6.md) (24 shared connections)
- [Community 7](Community_7.md) (11 shared connections)
- [Community 13](Community_13.md) (6 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 37](Community_37.md) (4 shared connections)
- [Community 334](Community_334.md) (4 shared connections)
- [Community 25](Community_25.md) (4 shared connections)
- [Community 402](Community_402.md) (4 shared connections)
- [Community 163](Community_163.md) (3 shared connections)
- [Community 64](Community_64.md) (3 shared connections)
- [Community 292](Community_292.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 140 (66%)
- INFERRED: 73 (34%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*