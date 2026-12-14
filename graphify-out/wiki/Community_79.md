# Community 79

> 78 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Cas tranchés — diagnostics de terrain** (32 connections) — `docs/CASE_STUDIES.md`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **Vroom STE : vérifier la conduite et l'arrêt audio (2026-11-05)** (6 connections) — `docs/CASE_STUDIES.md`
- **3. MFP 68901 (mfp.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.updateTimers()** (5 connections) — `src/io/Mfp.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **testTtCback()** (5 connections) — `tests/tt_ciin_logic.cpp`
- **function** (5 connections)
- **P1 — Timing systémique (dérives d'horloge, phase CPU↔faisceau)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.beginFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (3 connections) — `docs/PERFORMANCE.md`
- *... and 53 more nodes in this community*

## Relationships

- [Community 451](Community_451.md) (28 shared connections)
- [Community 6](Community_6.md) (17 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 24](Community_24.md) (7 shared connections)
- [Community 71](Community_71.md) (6 shared connections)
- [Community 87](Community_87.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 95](Community_95.md) (2 shared connections)
- [Community 223](Community_223.md) (2 shared connections)
- [Community 9](Community_9.md) (2 shared connections)
- [Community 163](Community_163.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CASE_STUDIES.md`
- `docs/HATARI_MAPPING.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Mfp.hpp`
- `tests/tt_ciin_logic.cpp`

## Audit Trail

- EXTRACTED: 130 (67%)
- INFERRED: 63 (33%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*