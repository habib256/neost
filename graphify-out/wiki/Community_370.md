# Community 370

> 21 nodes

## Key Concepts

- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **.runFrame()** (17 connections) — `src/core/Machine.hpp`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **.rollFrameInInstruction_()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04)** (4 connections) — `docs/CASE_STUDIES.md`
- **Abort** (3 connections) — `src/core/EmuFiber.hpp`
- **.endTimeslice()** (3 connections) — `src/core/Cpu68k.hpp`
- **.requestParkedAbort()** (3 connections) — `src/core/Machine.hpp`
- **.stepInstruction()** (3 connections) — `src/core/Machine.hpp`
- **A34 — un seul modèle d'exécution, et les 83 verrous du cœur sont enfin classés (2026-08-28)** (3 connections) — `CHANGELOG.md`
- **Blit HOG : la trame continue, l'hôte reprend la main (2026-11-11)** (3 connections) — `CHANGELOG.md`
- **Blit HOG long sur le web et Android (2026-11-12)** (3 connections) — `CHANGELOG.md`
- **Les bandes de Super Hang-On : UNE trame de transitoire faisait sauter le cadre pendant 0,6 s (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **.yield()** (2 connections) — `src/core/EmuFiber.hpp`
- **.lastRunFrames()** (2 connections) — `src/core/Machine.hpp`
- **rollCb_** (2 connections) — `src/core/Scheduler.hpp`
- **Switchblade : une VBL du TOS acquitte le READ TRACK du chargeur (2026-11-04)** (2 connections) — `docs/CASE_STUDIES.md`
- **Vroom sous TOS 2.06 : la VBL désélectionne le lecteur pendant le chargement (2026-11-04)** (2 connections) — `docs/CASE_STUDIES.md`

## Relationships

- [Community 10](Community_10.md) (6 shared connections)
- [Community 175](Community_175.md) (5 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 59](Community_59.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 87](Community_87.md) (3 shared connections)
- [Community 76](Community_76.md) (3 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 49](Community_49.md) (2 shared connections)
- [Community 230](Community_230.md) (2 shared connections)
- [Community 48](Community_48.md) (2 shared connections)
- [Community 803](Community_803.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CASE_STUDIES.md`
- `docs/CPU_SWAP_GATE.md`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 26 (34%)
- INFERRED: 50 (66%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*