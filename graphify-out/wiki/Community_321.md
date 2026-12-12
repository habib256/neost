# Community 321

> 44 nodes

## Key Concepts

- **.schedule()** (55 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **Machine::wireCrossbar()** (22 connections) — `src/core/Machine.cpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.lineStartAt_()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **.hblankAt()** (9 connections) — `src/io/Mfp.hpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.videlGrid()** (8 connections) — `src/core/Shifter.hpp`
- **.setJoystick()** (7 connections) — `src/io/Ikbd.hpp`
- **.tbiLevelAt()** (7 connections) — `src/core/Machine.hpp`
- **.timerBEdgeCycle()** (7 connections) — `src/core/Machine.hpp`
- **Machine::armDspSlice()** (7 connections) — `src/core/Machine.cpp`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **.armCrossbar()** (6 connections) — `src/core/Machine.hpp`
- **.timerBStartOfLine()** (6 connections) — `src/io/Mfp.hpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- *... and 19 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (48 shared connections)
- [Community 10](Community_10.md) (44 shared connections)
- [Community 7](Community_7.md) (20 shared connections)
- [Community 5](Community_5.md) (14 shared connections)
- [Community 499](Community_499.md) (12 shared connections)
- [Community 13](Community_13.md) (11 shared connections)
- [Community 24](Community_24.md) (11 shared connections)
- [Community 27](Community_27.md) (10 shared connections)
- [Community 71](Community_71.md) (10 shared connections)
- [Community 25](Community_25.md) (9 shared connections)
- [Community 215](Community_215.md) (7 shared connections)
- [Community 133](Community_133.md) (6 shared connections)

## Source Files

- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/core/YM2149.hpp`
- `src/io/FalconIde.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`

## Audit Trail

- EXTRACTED: 116 (32%)
- INFERRED: 245 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*