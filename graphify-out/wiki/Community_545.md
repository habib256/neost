# Community 545

> 137 nodes

## Key Concepts

- **.schedule()** (58 connections) — `src/core/Scheduler.hpp`
- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (50 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.runTo()** (13 connections) — `src/core/Crossbar.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **Machine::syncDsp()** (9 connections) — `src/core/Machine.cpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **.advanceMicrowire()** (7 connections) — `src/core/DmaSound.hpp`
- **.syncDsp()** (7 connections) — `src/core/Machine.hpp`
- **.tbiLevelAt()** (7 connections) — `src/core/Machine.hpp`
- **.timerBEdgeCycle()** (7 connections) — `src/core/Machine.hpp`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- *... and 112 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (59 shared connections)
- [Community 605](Community_605.md) (43 shared connections)
- [Community 10](Community_10.md) (29 shared connections)
- [Community 5](Community_5.md) (24 shared connections)
- [Community 7](Community_7.md) (22 shared connections)
- [Community 71](Community_71.md) (18 shared connections)
- [Community 172](Community_172.md) (17 shared connections)
- [Community 85](Community_85.md) (11 shared connections)
- [Community 27](Community_27.md) (9 shared connections)
- [Community 13](Community_13.md) (9 shared connections)
- [Community 25](Community_25.md) (9 shared connections)
- [Community 163](Community_163.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/core/YM2149.hpp`
- `src/io/FalconIde.cpp`
- `src/io/Fdc.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`

## Audit Trail

- EXTRACTED: 251 (47%)
- INFERRED: 286 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*