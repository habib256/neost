# Community 125

> 50 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `CHANGELOG.md`
- **Cœur & boot** (7 connections) — `docs/IMPLEMENTED.md`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **P1 — Timing systémique (dérives d'horloge, phase CPU↔faisceau)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.runBlitterTo()** (4 connections) — `src/core/Scheduler.hpp`
- **cpuHzInt()** (4 connections) — `src/core/Pacing.hpp`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **.endTimeslice()** (3 connections) — `src/core/Cpu68k.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **busHzExact()** (3 connections) — `src/core/Pacing.hpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.peekNextDue()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- *... and 25 more nodes in this community*

## Relationships

- [Community 627](Community_627.md) (19 shared connections)
- [Community 13](Community_13.md) (13 shared connections)
- [Community 6](Community_6.md) (9 shared connections)
- [Community 37](Community_37.md) (7 shared connections)
- [Community 243](Community_243.md) (5 shared connections)
- [Community 653](Community_653.md) (5 shared connections)
- [Community 553](Community_553.md) (3 shared connections)
- [Community 632](Community_632.md) (3 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 123](Community_123.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 170](Community_170.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/IMPLEMENTED.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Cpu68k.hpp`
- `src/core/Pacing.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 92 (61%)
- INFERRED: 60 (39%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*