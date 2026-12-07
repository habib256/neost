# Community 113

> 33 nodes

## Key Concepts

- **.videl()** (21 connections) — `src/core/Bus.hpp`
- **Machine::onHbl()** (21 connections) — `src/core/Machine.cpp`
- **.scheduleFrameEvents()** (15 connections) — `src/core/Machine.hpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **Vidéo (Shifter)** (13 connections) — `docs/IMPLEMENTED.md`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **.nativeTiming()** (11 connections) — `src/core/Shifter.hpp`
- **.lineStartAt_()** (8 connections) — `src/core/Machine.hpp`
- **Machine::finalizeFrame_()** (8 connections) — `src/core/Machine.cpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **Machine::beginFrame_()** (7 connections) — `src/core/Machine.cpp`
- **.videlGrid()** (7 connections) — `src/core/Shifter.hpp`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **.geometry()** (6 connections) — `src/core/Shifter.hpp`
- **.timerBStartOfLine()** (6 connections) — `src/io/Mfp.hpp`
- **.frameTimingChanged()** (6 connections) — `src/core/Shifter.hpp`
- **.liveLineLength()** (6 connections) — `src/core/Shifter.hpp`
- **.rasterLines()** (6 connections) — `src/core/Shifter.hpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **.commitAnchor()** (5 connections) — `src/core/Shifter.hpp`
- **.endVideoLine()** (5 connections) — `src/core/Shifter.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPosLine()** (5 connections) — `src/core/Machine.hpp`
- *... and 8 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (26 shared connections)
- [Community 5](Community_5.md) (24 shared connections)
- [Community 6](Community_6.md) (20 shared connections)
- [Community 161](Community_161.md) (16 shared connections)
- [Community 138](Community_138.md) (9 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 176](Community_176.md) (6 shared connections)
- [Community 155](Community_155.md) (4 shared connections)
- [Community 127](Community_127.md) (3 shared connections)
- [Community 447](Community_447.md) (3 shared connections)
- [Community 283](Community_283.md) (2 shared connections)

## Source Files

- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 97 (49%)
- INFERRED: 102 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*