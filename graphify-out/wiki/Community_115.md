# Community 115

> 91 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (8 connections) — `src/core/Scheduler.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.beginFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- **Callback** (2 connections)
- **endSlice_** (2 connections) — `src/core/Scheduler.hpp`
- **liveClock_** (2 connections) — `src/core/Scheduler.hpp`
- **rollCb_** (2 connections) — `src/core/Scheduler.hpp`
- **SRC_COUNT** (2 connections) — `src/core/Scheduler.hpp`
- *... and 66 more nodes in this community*

## Relationships

- [Community 39](Community_39.md) (28 shared connections)
- [Community 10](Community_10.md) (12 shared connections)
- [Community 88](Community_88.md) (11 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 37](Community_37.md) (4 shared connections)
- [Community 163](Community_163.md) (2 shared connections)
- [Community 129](Community_129.md) (1 shared connections)
- [Community 632](Community_632.md) (1 shared connections)
- [Community 96](Community_96.md) (1 shared connections)
- [Community 298](Community_298.md) (1 shared connections)
- [Community 166](Community_166.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 146 (82%)
- INFERRED: 31 (18%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*