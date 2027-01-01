# Community 38

> 94 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.runMfpTimersTo()** (12 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (10 connections) — `src/core/Scheduler.hpp`
- **9. CPU / cycles / ordonnanceur — `Cpu68k.cpp`, `Scheduler.hpp`, `Pacing.hpp` ↔ `cycInt.c`, `cycles.c`, `clocks_timings.c`, `hatari-glue.c`, `newcpu.c`** (10 connections) — `docs/HATARI_MAPPING.md`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **P1 — Timing systémique (dérives d'horloge, phase CPU↔faisceau)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (4 connections) — `src/core/Scheduler.hpp`
- **defaultWakeState()** (4 connections) — `src/core/VideoGlue.hpp`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `docs/archive/CHANGELOG_0.6.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.peekNextDue()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- **envWakeState()** (2 connections) — `src/core/VideoGlue.hpp`
- **Callback** (2 connections)
- **endSlice_** (2 connections) — `src/core/Scheduler.hpp`
- **liveClock_** (2 connections) — `src/core/Scheduler.hpp`
- *... and 69 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (21 shared connections)
- [Community 505](Community_505.md) (17 shared connections)
- [Community 52](Community_52.md) (6 shared connections)
- [Community 244](Community_244.md) (5 shared connections)
- [Community 899](Community_899.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 200](Community_200.md) (2 shared connections)
- [Community 163](Community_163.md) (2 shared connections)
- [Community 67](Community_67.md) (2 shared connections)
- [Community 36](Community_36.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 12](Community_12.md) (1 shared connections)

## Source Files

- `docs/HATARI_MAPPING.md`
- `docs/archive/CHANGELOG_0.6.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `docs/archive/TOS206_DOUBLE_FAUTE_2026-11.md`
- `src/core/Scheduler.hpp`
- `src/core/VideoGlue.hpp`

## Audit Trail

- EXTRACTED: 139 (78%)
- INFERRED: 40 (22%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*