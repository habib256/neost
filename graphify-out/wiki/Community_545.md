# Community 545

> 72 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **.stepInstruction()** (24 connections) — `src/core/Machine.hpp`
- **Rig** (16 connections) — `tests/machine_timer_b_aer_logic.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Rig** (8 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **.Rig()** (7 connections) — `tests/machine_timer_b_aer_logic.cpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.frameRelCycle()** (5 connections) — `src/core/Machine.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.Rig()** (4 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **.vbl()** (4 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.runBlitterTo()** (4 connections) — `src/core/Scheduler.hpp`
- **TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04)** (4 connections) — `docs/CASE_STUDIES.md`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **.setFrameRollover()** (3 connections) — `src/core/Scheduler.hpp`
- *... and 47 more nodes in this community*

## Relationships

- [Community 419](Community_419.md) (33 shared connections)
- [Community 303](Community_303.md) (14 shared connections)
- [Community 20](Community_20.md) (5 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 59](Community_59.md) (4 shared connections)
- [Community 592](Community_592.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 102](Community_102.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 131](Community_131.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CASE_STUDIES.md`
- `docs/PERFORMANCE.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/machine_timer_b_aer_logic.cpp`

## Audit Trail

- EXTRACTED: 123 (63%)
- INFERRED: 73 (37%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*