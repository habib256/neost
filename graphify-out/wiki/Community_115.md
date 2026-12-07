# Community 115

> 96 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (8 connections) — `src/core/Scheduler.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **Mfp::updateTimers()** (5 connections) — `src/io/Mfp.cpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.beginFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- **Callback** (2 connections)
- **endSlice_** (2 connections) — `src/core/Scheduler.hpp`
- *... and 71 more nodes in this community*

## Relationships

- [Community 39](Community_39.md) (29 shared connections)
- [Community 383](Community_383.md) (13 shared connections)
- [Community 10](Community_10.md) (11 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 37](Community_37.md) (4 shared connections)
- [Community 59](Community_59.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 359](Community_359.md) (1 shared connections)
- [Community 214](Community_214.md) (1 shared connections)
- [Community 234](Community_234.md) (1 shared connections)
- [Community 262](Community_262.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CASE_STUDIES.md`
- `docs/PERFORMANCE.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Mfp.cpp`

## Audit Trail

- EXTRACTED: 152 (80%)
- INFERRED: 37 (20%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*