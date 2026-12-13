# Community 95

> 92 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **P1 — Timing systémique (dérives d'horloge, phase CPU↔faisceau)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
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
- *... and 67 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (21 shared connections)
- [Community 24](Community_24.md) (20 shared connections)
- [Community 87](Community_87.md) (6 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 583](Community_583.md) (2 shared connections)
- [Community 127](Community_127.md) (1 shared connections)
- [Community 481](Community_481.md) (1 shared connections)
- [Community 20](Community_20.md) (1 shared connections)
- [Community 176](Community_176.md) (1 shared connections)
- [Community 32](Community_32.md) (1 shared connections)
- [Community 128](Community_128.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 137 (78%)
- INFERRED: 38 (22%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*