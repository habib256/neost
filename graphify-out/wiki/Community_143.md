# Community 143

> 69 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Cas tranchés — diagnostics de terrain** (37 connections) — `docs/CASE_STUDIES.md`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **.runFrame()** (18 connections) — `src/core/Machine.hpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `CHANGELOG.md`
- **.resbReset()** (7 connections) — `src/core/DmaSound.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **function** (5 connections)
- **cpuHzInt()** (4 connections) — `src/core/Pacing.hpp`
- **TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04)** (4 connections) — `docs/CASE_STUDIES.md`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **busHzExact()** (3 connections) — `src/core/Pacing.hpp`
- **Les bandes de Super Hang-On : UNE trame de transitoire faisait sauter le cadre pendant 0,6 s (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **.armedInvariant()** (2 connections) — `src/core/Scheduler.hpp`
- **.isMfpTimer()** (2 connections) — `src/core/Scheduler.hpp`
- **.peekNextDue()** (2 connections) — `src/core/Scheduler.hpp`
- **.setEndSlice()** (2 connections) — `src/core/Scheduler.hpp`
- **Callback** (2 connections)
- *... and 44 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (19 shared connections)
- [Community 593](Community_593.md) (16 shared connections)
- [Community 71](Community_71.md) (9 shared connections)
- [Community 85](Community_85.md) (8 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 48](Community_48.md) (5 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 5](Community_5.md) (4 shared connections)
- [Community 899](Community_899.md) (3 shared connections)
- [Community 65](Community_65.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 545](Community_545.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CASE_STUDIES.md`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 112 (57%)
- INFERRED: 85 (43%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*