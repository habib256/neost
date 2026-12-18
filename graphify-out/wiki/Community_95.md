# Community 95

> 112 nodes

## Key Concepts

- **.schedule()** (58 connections) — `src/core/Scheduler.hpp`
- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (50 connections) — `src/core/Scheduler.hpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **.tbiLevelAt()** (7 connections) — `src/core/Machine.hpp`
- **.timerBEdgeCycle()** (7 connections) — `src/core/Machine.hpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **.timerBStartOfLine()** (6 connections) — `src/io/Mfp.hpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **Ikbd::resetMcu()** (5 connections) — `src/io/IkbdMcu.cpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- *... and 87 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (43 shared connections)
- [Community 605](Community_605.md) (32 shared connections)
- [Community 10](Community_10.md) (25 shared connections)
- [Community 7](Community_7.md) (22 shared connections)
- [Community 203](Community_203.md) (14 shared connections)
- [Community 13](Community_13.md) (14 shared connections)
- [Community 71](Community_71.md) (12 shared connections)
- [Community 85](Community_85.md) (9 shared connections)
- [Community 12](Community_12.md) (7 shared connections)
- [Community 5](Community_5.md) (7 shared connections)
- [Community 25](Community_25.md) (7 shared connections)
- [Community 419](Community_419.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`

## Audit Trail

- EXTRACTED: 189 (49%)
- INFERRED: 198 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*