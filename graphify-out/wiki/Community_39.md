# Community 39

> 55 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **Rig** (9 connections) — `tests/mfp_pulse_logic.cpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **.advance()** (3 connections) — `tests/mfp_pulse_logic.cpp`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.peekNextDue()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- **Callback** (2 connections)
- **endSlice_** (2 connections) — `src/core/Scheduler.hpp`
- *... and 30 more nodes in this community*

## Relationships

- [Community 125](Community_125.md) (13 shared connections)
- [Community 142](Community_142.md) (11 shared connections)
- [Community 10](Community_10.md) (10 shared connections)
- [Community 7](Community_7.md) (5 shared connections)
- [Community 117](Community_117.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 52](Community_52.md) (4 shared connections)
- [Community 37](Community_37.md) (4 shared connections)
- [Community 293](Community_293.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 41](Community_41.md) (3 shared connections)
- [Community 452](Community_452.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `tests/mfp_pulse_logic.cpp`

## Audit Trail

- EXTRACTED: 105 (74%)
- INFERRED: 37 (26%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*