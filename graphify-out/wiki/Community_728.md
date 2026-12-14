# Community 728

> 41 nodes

## Key Concepts

- **testPacing()** (21 connections) — `tests/selftest_logic.cpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **AudioPacer** (15 connections) — `src/core/Pacing.hpp`
- **FramePacer** (13 connections) — `src/core/Pacing.hpp`
- **.runFrame()** (10 connections) — `src/core/Machine.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `CHANGELOG.md`
- **.resync()** (7 connections) — `src/core/Pacing.hpp`
- **.runDue()** (7 connections) — `src/core/Pacing.hpp`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **.due()** (6 connections) — `src/core/Pacing.hpp`
- **frameMillis()** (6 connections) — `src/core/Pacing.hpp`
- **.samplesForFrame()** (5 connections) — `src/core/Pacing.hpp`
- **.nominalSamplesForFrame()** (4 connections) — `src/core/Pacing.hpp`
- **.setSpeed()** (4 connections) — `src/core/Pacing.hpp`
- **cpuHzInt()** (4 connections) — `src/core/Pacing.hpp`
- **A28 — le servo audio et la cadence rentrent dans le cœur (2026-08-28)** (4 connections) — `CHANGELOG.md`
- **.requestParkedAbort()** (3 connections) — `src/core/Machine.hpp`
- **.applyMasterVolume()** (3 connections) — `src/core/Pacing.hpp`
- **.advance()** (3 connections) — `src/core/Pacing.hpp`
- **.maxCatchUp()** (3 connections) — `src/core/Pacing.hpp`
- **busHzExact()** (3 connections) — `src/core/Pacing.hpp`
- **frameNanos()** (3 connections) — `src/core/Pacing.hpp`
- **A34 — un seul modèle d'exécution, et les 83 verrous du cœur sont enfin classés (2026-08-28)** (3 connections) — `CHANGELOG.md`
- **Blit HOG long sur le web et Android (2026-11-12)** (3 connections) — `CHANGELOG.md`
- **Les bandes de Super Hang-On : UNE trame de transitoire faisait sauter le cadre pendant 0,6 s (2026-09-02)** (3 connections) — `CHANGELOG.md`
- *... and 16 more nodes in this community*

## Relationships

- [Community 127](Community_127.md) (9 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 696](Community_696.md) (4 shared connections)
- [Community 195](Community_195.md) (3 shared connections)
- [Community 442](Community_442.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 94](Community_94.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 245](Community_245.md) (2 shared connections)
- [Community 697](Community_697.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 64 (51%)
- INFERRED: 62 (49%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*