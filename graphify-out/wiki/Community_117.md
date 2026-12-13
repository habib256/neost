# Community 117

> 36 nodes

## Key Concepts

- **testPacing()** (21 connections) — `tests/selftest_logic.cpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **AudioPacer** (15 connections) — `src/core/Pacing.hpp`
- **FramePacer** (13 connections) — `src/core/Pacing.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `CHANGELOG.md`
- **.resync()** (7 connections) — `src/core/Pacing.hpp`
- **.runDue()** (7 connections) — `src/core/Pacing.hpp`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **.due()** (6 connections) — `src/core/Pacing.hpp`
- **frameMillis()** (6 connections) — `src/core/Pacing.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **.samplesForFrame()** (5 connections) — `src/core/Pacing.hpp`
- **.nominalSamplesForFrame()** (4 connections) — `src/core/Pacing.hpp`
- **.setSpeed()** (4 connections) — `src/core/Pacing.hpp`
- **cpuHzInt()** (4 connections) — `src/core/Pacing.hpp`
- **A28 — le servo audio et la cadence rentrent dans le cœur (2026-08-28)** (4 connections) — `CHANGELOG.md`
- **.endTimeslice()** (3 connections) — `src/core/Cpu68k.hpp`
- **.applyMasterVolume()** (3 connections) — `src/core/Pacing.hpp`
- **.advance()** (3 connections) — `src/core/Pacing.hpp`
- **.maxCatchUp()** (3 connections) — `src/core/Pacing.hpp`
- **busHzExact()** (3 connections) — `src/core/Pacing.hpp`
- **frameNanos()** (3 connections) — `src/core/Pacing.hpp`
- **.clampStereo()** (2 connections) — `src/core/Pacing.hpp`
- **.volumeSmoothed()** (2 connections) — `src/core/Pacing.hpp`
- *... and 11 more nodes in this community*

## Relationships

- [Community 405](Community_405.md) (9 shared connections)
- [Community 24](Community_24.md) (6 shared connections)
- [Community 94](Community_94.md) (5 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 62](Community_62.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 113](Community_113.md) (2 shared connections)
- [Community 49](Community_49.md) (2 shared connections)
- [Community 239](Community_239.md) (1 shared connections)
- [Community 191](Community_191.md) (1 shared connections)
- [Community 27](Community_27.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Shifter.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 61 (53%)
- INFERRED: 54 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*