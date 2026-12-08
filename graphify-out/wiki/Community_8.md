# Community 8

> 85 nodes

## Key Concepts

- **.schedule()** (55 connections) — `src/core/Scheduler.hpp`
- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **.scheduleFrameEvents()** (15 connections) — `src/core/Machine.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **.nativeTiming()** (11 connections) — `src/core/Shifter.hpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **.lineStartAt_()** (8 connections) — `src/core/Machine.hpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `CHANGELOG.md`
- **.setJoystick()** (7 connections) — `src/io/Ikbd.hpp`
- **.tbiLevelAt()** (7 connections) — `src/core/Machine.hpp`
- **.timerBEdgeCycle()** (7 connections) — `src/core/Machine.hpp`
- **Ikbd::stopJoystickSampling()** (7 connections) — `src/io/Ikbd.cpp`
- **.videlGrid()** (7 connections) — `src/core/Shifter.hpp`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- *... and 60 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (48 shared connections)
- [Community 10](Community_10.md) (39 shared connections)
- [Community 627](Community_627.md) (28 shared connections)
- [Community 5](Community_5.md) (14 shared connections)
- [Community 13](Community_13.md) (12 shared connections)
- [Community 402](Community_402.md) (11 shared connections)
- [Community 37](Community_37.md) (11 shared connections)
- [Community 243](Community_243.md) (9 shared connections)
- [Community 25](Community_25.md) (9 shared connections)
- [Community 7](Community_7.md) (8 shared connections)
- [Community 102](Community_102.md) (7 shared connections)
- [Community 27](Community_27.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/IMPLEMENTED.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`

## Audit Trail

- EXTRACTED: 197 (44%)
- INFERRED: 247 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*