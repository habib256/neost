# Community 95

> 103 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.stepInstruction()** (24 connections) — `src/core/Machine.hpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Rig** (8 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.Rig()** (4 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **.vbl()** (4 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **.wprt()** (4 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04)** (4 connections) — `docs/CASE_STUDIES.md`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- **Super Hang-On : le vrai coupable était `MFP_UpdateTimers` — que j'avais porté puis retiré le matin même (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **.video()** (2 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- *... and 78 more nodes in this community*

## Relationships

- [Community 419](Community_419.md) (33 shared connections)
- [Community 6](Community_6.md) (12 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 7](Community_7.md) (5 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 163](Community_163.md) (4 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 592](Community_592.md) (3 shared connections)
- [Community 20](Community_20.md) (3 shared connections)
- [Community 140](Community_140.md) (3 shared connections)
- [Community 102](Community_102.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CASE_STUDIES.md`
- `docs/PERFORMANCE.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `tests/machine_fdc_media_vbl_logic.cpp`

## Audit Trail

- EXTRACTED: 155 (71%)
- INFERRED: 62 (29%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*