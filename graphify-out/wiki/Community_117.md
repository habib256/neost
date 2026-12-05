# Community 117

> 29 nodes

## Key Concepts

- **.liveNow()** (97 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.scheduleFrameEvents()** (15 connections) — `src/core/Machine.hpp`
- **.onTimerExpire()** (10 connections) — `src/io/Mfp.hpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **.hblankAt()** (9 connections) — `src/io/Mfp.hpp`
- **.setTbiLine()** (9 connections) — `src/io/Mfp.hpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.tbiLevelAt()** (7 connections) — `src/core/Machine.hpp`
- **.timerBEdgeCycle()** (7 connections) — `src/core/Machine.hpp`
- **.scheduleSerialRx()** (7 connections) — `src/io/Mfp.hpp`
- **.scheduleSerialTxHalfBits()** (7 connections) — `src/io/Mfp.hpp`
- **.Rig()** (7 connections) — `tests/machine_timer_b_aer_logic.cpp`
- **Mfp::onSerialRxEvent()** (7 connections) — `src/io/Mfp.cpp`
- **.armCrossbar()** (6 connections) — `src/core/Machine.hpp`
- **.onTimerB()** (5 connections) — `src/core/Machine.hpp`
- **.frameRelCycle()** (5 connections) — `src/core/Machine.hpp`
- **Mfp::hblank()** (5 connections) — `src/io/Mfp.cpp`
- **.tbiTracked()** (5 connections) — `src/io/Mfp.hpp`
- **MidiAcia::armRxPace()** (5 connections) — `src/io/MidiAcia.cpp`
- *... and 4 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (57 shared connections)
- [Community 10](Community_10.md) (33 shared connections)
- [Community 7](Community_7.md) (31 shared connections)
- [Community 13](Community_13.md) (16 shared connections)
- [Community 142](Community_142.md) (15 shared connections)
- [Community 19](Community_19.md) (12 shared connections)
- [Community 161](Community_161.md) (11 shared connections)
- [Community 25](Community_25.md) (11 shared connections)
- [Community 125](Community_125.md) (10 shared connections)
- [Community 37](Community_37.md) (7 shared connections)
- [Community 5](Community_5.md) (6 shared connections)
- [Community 27](Community_27.md) (6 shared connections)

## Source Files

- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/FalconIde.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `tests/machine_timer_b_aer_logic.cpp`

## Audit Trail

- EXTRACTED: 83 (25%)
- INFERRED: 249 (75%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*