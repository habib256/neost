# Community 191

> 100 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **3. MFP 68901 (mfp.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **3. Les optimisations, et ce qu'elles paient** (6 connections) — `docs/PERFORMANCE.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.updateTimers()** (5 connections) — `src/io/Mfp.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **P1 — Timing systémique (dérives d'horloge, phase CPU↔faisceau)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.beginFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (3 connections) — `docs/PERFORMANCE.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- *... and 75 more nodes in this community*

## Relationships

- [Community 214](Community_214.md) (34 shared connections)
- [Community 6](Community_6.md) (19 shared connections)
- [Community 10](Community_10.md) (11 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 635](Community_635.md) (2 shared connections)
- [Community 475](Community_475.md) (1 shared connections)
- [Community 560](Community_560.md) (1 shared connections)
- [Community 256](Community_256.md) (1 shared connections)
- [Community 176](Community_176.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_MAPPING.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 154 (75%)
- INFERRED: 50 (25%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*