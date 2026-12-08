# Community 8

> 45 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.runBlitterTo()** (4 connections) — `src/core/Scheduler.hpp`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.peekNextDue()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- **Callback** (2 connections)
- **endSlice_** (2 connections) — `src/core/Scheduler.hpp`
- **liveClock_** (2 connections) — `src/core/Scheduler.hpp`
- **SRC_COUNT** (2 connections) — `src/core/Scheduler.hpp`
- *... and 20 more nodes in this community*

## Relationships

- [Community 627](Community_627.md) (26 shared connections)
- [Community 13](Community_13.md) (12 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 38](Community_38.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 37](Community_37.md) (3 shared connections)
- [Community 653](Community_653.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 170](Community_170.md) (2 shared connections)
- [Community 59](Community_59.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 460](Community_460.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 94 (73%)
- INFERRED: 35 (27%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*