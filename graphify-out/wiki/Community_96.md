# Community 96

> 15 nodes

## Key Concepts

- **.runTo()** (11 connections) — `src/core/Crossbar.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **.nativeTiming()** (11 connections) — `src/core/Shifter.hpp`
- **.lineStartAt_()** (8 connections) — `src/core/Machine.hpp`
- **Machine::finalizeFrame_()** (8 connections) — `src/core/Machine.cpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **.videlGrid()** (7 connections) — `src/core/Shifter.hpp`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **.timerBStartOfLine()** (6 connections) — `src/io/Mfp.hpp`
- **.rasterLines()** (6 connections) — `src/core/Shifter.hpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **.timerBPosLine()** (5 connections) — `src/core/Machine.hpp`
- **Shifter::beamLineActive()** (5 connections) — `src/core/VideoCounter.cpp`
- **.run()** (2 connections) — `tests/crossbar_logic.cpp`

## Relationships

- [Community 10](Community_10.md) (14 shared connections)
- [Community 5](Community_5.md) (10 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 88](Community_88.md) (7 shared connections)
- [Community 133](Community_133.md) (5 shared connections)
- [Community 62](Community_62.md) (4 shared connections)
- [Community 138](Community_138.md) (3 shared connections)
- [Community 39](Community_39.md) (2 shared connections)
- [Community 452](Community_452.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 399](Community_399.md) (2 shared connections)
- [Community 218](Community_218.md) (1 shared connections)

## Source Files

- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`
- `src/io/Mfp.hpp`
- `tests/crossbar_logic.cpp`

## Audit Trail

- EXTRACTED: 46 (53%)
- INFERRED: 41 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*