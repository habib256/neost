# Community 95

> 127 nodes

## Key Concepts

- **.schedule()** (58 connections) — `src/core/Scheduler.hpp`
- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Source** (52 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (50 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **.onHbl()** (11 connections) — `src/core/Machine.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncDsp()** (8 connections) — `src/core/Machine.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `CHANGELOG.md`
- **.resbReset()** (7 connections) — `src/core/DmaSound.hpp`
- **.tbiLevelAt()** (7 connections) — `src/core/Machine.hpp`
- **.timerBEdgeCycle()** (7 connections) — `src/core/Machine.hpp`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **.armCrossbar()** (6 connections) — `src/core/Machine.hpp`
- **.timerBStartOfLine()** (6 connections) — `src/io/Mfp.hpp`
- **Démos Falcon et TT (2026-12-04)** (6 connections) — `docs/CASE_STUDIES.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- *... and 102 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (50 shared connections)
- [Community 10](Community_10.md) (32 shared connections)
- [Community 7](Community_7.md) (23 shared connections)
- [Community 592](Community_592.md) (19 shared connections)
- [Community 419](Community_419.md) (19 shared connections)
- [Community 71](Community_71.md) (14 shared connections)
- [Community 13](Community_13.md) (14 shared connections)
- [Community 481](Community_481.md) (14 shared connections)
- [Community 85](Community_85.md) (11 shared connections)
- [Community 51](Community_51.md) (9 shared connections)
- [Community 25](Community_25.md) (9 shared connections)
- [Community 5](Community_5.md) (8 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CASE_STUDIES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/io/Ikbd.cpp`
- `src/io/IkbdMcu.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`

## Audit Trail

- EXTRACTED: 222 (47%)
- INFERRED: 247 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*