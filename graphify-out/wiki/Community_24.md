# Community 24

> 59 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `CHANGELOG.md`
- **.stepInstruction()** (22 connections) — `src/core/Machine.hpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.Rig()** (7 connections) — `tests/machine_timer_b_aer_logic.cpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.frameRelCycle()** (5 connections) — `src/core/Machine.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.processIack()** (4 connections) — `src/io/Scc.hpp`
- **.vbl()** (4 connections) — `tests/machine_fdc_media_vbl_logic.cpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.runBlitterTo()** (4 connections) — `src/core/Scheduler.hpp`
- **.reset()** (4 connections) — `src/io/Scu.hpp`
- **TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04)** (4 connections) — `docs/CASE_STUDIES.md`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- *... and 34 more nodes in this community*

## Relationships

- [Community 592](Community_592.md) (25 shared connections)
- [Community 7](Community_7.md) (15 shared connections)
- [Community 10](Community_10.md) (12 shared connections)
- [Community 419](Community_419.md) (7 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 163](Community_163.md) (4 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 36](Community_36.md) (4 shared connections)
- [Community 233](Community_233.md) (4 shared connections)
- [Community 140](Community_140.md) (4 shared connections)
- [Community 541](Community_541.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CASE_STUDIES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/machine_timer_b_aer_logic.cpp`

## Audit Trail

- EXTRACTED: 107 (54%)
- INFERRED: 90 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*