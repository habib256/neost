# Community 102

> 34 nodes

## Key Concepts

- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **testPacing()** (16 connections) — `tests/selftest_logic.cpp`
- **AudioPacer** (14 connections) — `src/core/Pacing.hpp`
- **FramePacer** (10 connections) — `src/core/Pacing.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `CHANGELOG.md`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **.resync()** (6 connections) — `src/core/Pacing.hpp`
- **.runDue()** (6 connections) — `src/core/Pacing.hpp`
- **frameMillis()** (6 connections) — `src/core/Pacing.hpp`
- **.firstEdgeSubAtOrAfter()** (5 connections) — `src/io/Mfp.hpp`
- **.samplesForFrame()** (5 connections) — `src/core/Pacing.hpp`
- **.due()** (5 connections) — `src/core/Pacing.hpp`
- **cpuHzInt()** (4 connections) — `src/core/Pacing.hpp`
- **A28 — le servo audio et la cadence rentrent dans le cœur (2026-08-28)** (4 connections) — `CHANGELOG.md`
- **.requestParkedAbort()** (3 connections) — `src/core/Machine.hpp`
- **.applyMasterVolume()** (3 connections) — `src/core/Pacing.hpp`
- **.fps()** (3 connections) — `src/core/Pacing.hpp`
- **.advance()** (3 connections) — `src/core/Pacing.hpp`
- **busHzExact()** (3 connections) — `src/core/Pacing.hpp`
- **frameNanos()** (3 connections) — `src/core/Pacing.hpp`
- **Blit HOG long sur le web et Android (2026-11-12)** (3 connections) — `CHANGELOG.md`
- **.yield()** (2 connections) — `src/core/EmuFiber.hpp`
- **.lastRunFrames()** (2 connections) — `src/core/Machine.hpp`
- **.clampStereo()** (2 connections) — `src/core/Pacing.hpp`
- **.volumeSmoothed()** (2 connections) — `src/core/Pacing.hpp`
- *... and 9 more nodes in this community*

## Relationships

- [Community 460](Community_460.md) (7 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 653](Community_653.md) (5 shared connections)
- [Community 94](Community_94.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 38](Community_38.md) (3 shared connections)
- [Community 153](Community_153.md) (3 shared connections)
- [Community 52](Community_52.md) (2 shared connections)
- [Community 239](Community_239.md) (1 shared connections)
- [Community 237](Community_237.md) (1 shared connections)
- [Community 59](Community_59.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/io/Mfp.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 53 (52%)
- INFERRED: 49 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*