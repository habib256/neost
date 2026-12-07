# Community 613

> 43 nodes

## Key Concepts

- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **Machine::onHbl()** (21 connections) — `src/core/Machine.cpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.scheduleFrameEvents()** (15 connections) — `src/core/Machine.hpp`
- **.runTo()** (11 connections) — `src/core/Crossbar.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **Machine::syncDsp()** (9 connections) — `src/core/Machine.cpp`
- **.lineStartAt_()** (8 connections) — `src/core/Machine.hpp`
- **Machine::finalizeFrame_()** (8 connections) — `src/core/Machine.cpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **.tbiLevelAt()** (7 connections) — `src/core/Machine.hpp`
- **.timerBEdgeCycle()** (7 connections) — `src/core/Machine.hpp`
- **.videlGrid()** (7 connections) — `src/core/Shifter.hpp`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **.armCrossbar()** (6 connections) — `src/core/Machine.hpp`
- **.timerBStartOfLine()** (6 connections) — `src/io/Mfp.hpp`
- *... and 18 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (45 shared connections)
- [Community 6](Community_6.md) (43 shared connections)
- [Community 5](Community_5.md) (16 shared connections)
- [Community 7](Community_7.md) (15 shared connections)
- [Community 27](Community_27.md) (12 shared connections)
- [Community 71](Community_71.md) (10 shared connections)
- [Community 13](Community_13.md) (9 shared connections)
- [Community 133](Community_133.md) (8 shared connections)
- [Community 161](Community_161.md) (8 shared connections)
- [Community 37](Community_37.md) (8 shared connections)
- [Community 52](Community_52.md) (6 shared connections)
- [Community 44](Community_44.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 115 (35%)
- INFERRED: 216 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*