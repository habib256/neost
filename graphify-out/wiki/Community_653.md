# Community 653

> 58 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **P2 — Datation d'événements localisée** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **3. Les optimisations, et ce qu'elles paient** (6 connections) — `docs/PERFORMANCE.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.debugBreakHit()** (5 connections) — `src/core/Machine.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **P1 — Timing systémique (dérives d'horloge, phase CPU↔faisceau)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.runBlitterTo()** (4 connections) — `src/core/Scheduler.hpp`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- *... and 33 more nodes in this community*

## Relationships

- [Community 303](Community_303.md) (29 shared connections)
- [Community 6](Community_6.md) (19 shared connections)
- [Community 10](Community_10.md) (7 shared connections)
- [Community 37](Community_37.md) (7 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 18](Community_18.md) (4 shared connections)
- [Community 59](Community_59.md) (3 shared connections)
- [Community 627](Community_627.md) (2 shared connections)
- [Community 36](Community_36.md) (2 shared connections)
- [Community 32](Community_32.md) (2 shared connections)
- [Community 632](Community_632.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 111 (66%)
- INFERRED: 57 (34%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*