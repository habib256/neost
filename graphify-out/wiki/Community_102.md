# Community 102

> 38 nodes

## Key Concepts

- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **testPacing()** (16 connections) — `tests/selftest_logic.cpp`
- **AudioPacer** (14 connections) — `src/core/Pacing.hpp`
- **FramePacer** (10 connections) — `src/core/Pacing.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `CHANGELOG.md`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **.setClock()** (6 connections) — `src/io/Mfp.hpp`
- **.resync()** (6 connections) — `src/core/Pacing.hpp`
- **.runDue()** (6 connections) — `src/core/Pacing.hpp`
- **frameMillis()** (6 connections) — `src/core/Pacing.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **.samplesForFrame()** (5 connections) — `src/core/Pacing.hpp`
- **.due()** (5 connections) — `src/core/Pacing.hpp`
- **cpuHzInt()** (4 connections) — `src/core/Pacing.hpp`
- **A28 — le servo audio et la cadence rentrent dans le cœur (2026-08-28)** (4 connections) — `CHANGELOG.md`
- **.resbReset()** (3 connections) — `src/core/DmaSound.hpp`
- **.requestParkedAbort()** (3 connections) — `src/core/Machine.hpp`
- **.applyMasterVolume()** (3 connections) — `src/core/Pacing.hpp`
- **.fps()** (3 connections) — `src/core/Pacing.hpp`
- **.advance()** (3 connections) — `src/core/Pacing.hpp`
- **busHzExact()** (3 connections) — `src/core/Pacing.hpp`
- **frameNanos()** (3 connections) — `src/core/Pacing.hpp`
- **2026-12-05 — DSP56001 : erreurs du SSI d'après le manuel, rustine d'Hatari retirée** (3 connections) — `CHANGELOG.md`
- **Blit HOG long sur le web et Android (2026-11-12)** (3 connections) — `CHANGELOG.md`
- *... and 13 more nodes in this community*

## Relationships

- [Community 460](Community_460.md) (7 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 130](Community_130.md) (5 shared connections)
- [Community 447](Community_447.md) (4 shared connections)
- [Community 18](Community_18.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 59](Community_59.md) (2 shared connections)
- [Community 123](Community_123.md) (2 shared connections)
- [Community 62](Community_62.md) (2 shared connections)
- [Community 85](Community_85.md) (2 shared connections)
- [Community 52](Community_52.md) (2 shared connections)
- [Community 94](Community_94.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/DmaSound.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Shifter.hpp`
- `src/io/Mfp.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 59 (52%)
- INFERRED: 55 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*