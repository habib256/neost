# Community 170

> 90 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **3. Les optimisations, et ce qu'elles paient** (6 connections) — `docs/PERFORMANCE.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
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
- **SRC_COUNT** (2 connections) — `src/core/Scheduler.hpp`
- **3.5 `busDiag` — un diagnostic éteint qui coûtait à chaque accès bus** (2 connections) — `docs/PERFORMANCE.md`
- **.Scheduler()** (1 connections) — `src/core/Scheduler.hpp`
- **array** (1 connections)
- *... and 65 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (22 shared connections)
- [Community 46](Community_46.md) (10 shared connections)
- [Community 7](Community_7.md) (5 shared connections)
- [Community 37](Community_37.md) (5 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 44](Community_44.md) (2 shared connections)
- [Community 632](Community_632.md) (2 shared connections)
- [Community 359](Community_359.md) (1 shared connections)
- [Community 113](Community_113.md) (1 shared connections)
- [Community 298](Community_298.md) (1 shared connections)
- [Community 163](Community_163.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 138 (87%)
- INFERRED: 21 (13%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*