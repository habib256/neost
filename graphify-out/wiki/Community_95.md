# Community 95

> 123 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **Cas tranchés — diagnostics de terrain** (35 connections) — `docs/CASE_STUDIES.md`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **.runFrame()** (18 connections) — `src/core/Machine.hpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.rollFrameInInstruction_()** (6 connections) — `src/core/Machine.hpp`
- **Vroom STE : vérifier la conduite et l'arrêt audio (2026-11-05)** (6 connections) — `docs/CASE_STUDIES.md`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **function** (5 connections)
- **Blitter** (5 connections) — `docs/IMPLEMENTED.md`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04)** (4 connections) — `docs/CASE_STUDIES.md`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **.endTimeslice()** (3 connections) — `src/core/Cpu68k.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Les bandes de Super Hang-On : UNE trame de transitoire faisait sauter le cadre pendant 0,6 s (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **.setWakeState()** (2 connections) — `src/core/Shifter.hpp`
- *... and 98 more nodes in this community*

## Relationships

- [Community 419](Community_419.md) (25 shared connections)
- [Community 13](Community_13.md) (16 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 71](Community_71.md) (7 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 5](Community_5.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 545](Community_545.md) (3 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 131](Community_131.md) (3 shared connections)
- [Community 163](Community_163.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CASE_STUDIES.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/IMPLEMENTED.md`
- `docs/PERFORMANCE.md`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 174 (69%)
- INFERRED: 79 (31%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*