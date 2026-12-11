# Community 51

> 30 nodes

## Key Concepts

- **.videl()** (25 connections) — `src/core/Bus.hpp`
- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **.nativeTiming()** (11 connections) — `src/core/Shifter.hpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.lineStartAt_()** (9 connections) — `src/core/Machine.hpp`
- **Machine::finalizeFrame_()** (8 connections) — `src/core/Machine.cpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **.videlGrid()** (8 connections) — `src/core/Shifter.hpp`
- **Machine::beginFrame_()** (7 connections) — `src/core/Machine.cpp`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **.timerBStartOfLine()** (6 connections) — `src/io/Mfp.hpp`
- **.rasterLines()** (6 connections) — `src/core/Shifter.hpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **Shifter::videlRowUnits()** (6 connections) — `src/core/Shifter.cpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPosLine()** (5 connections) — `src/core/Machine.hpp`
- **.tbiTracked()** (5 connections) — `src/io/Mfp.hpp`
- **Shifter::beamLineActive()** (5 connections) — `src/core/VideoCounter.cpp`
- **.liveLineLength()** (5 connections) — `src/core/Shifter.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- *... and 5 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (32 shared connections)
- [Community 5](Community_5.md) (22 shared connections)
- [Community 467](Community_467.md) (16 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 169](Community_169.md) (7 shared connections)
- [Community 155](Community_155.md) (6 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 196](Community_196.md) (4 shared connections)
- [Community 62](Community_62.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 120](Community_120.md) (3 shared connections)
- [Community 504](Community_504.md) (3 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `src/core/Bus.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 83 (44%)
- INFERRED: 106 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*