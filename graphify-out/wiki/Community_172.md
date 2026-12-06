# Community 172

> 24 nodes

## Key Concepts

- **.scheduleFrameEvents()** (15 connections) — `src/core/Machine.hpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **.nativeTiming()** (11 connections) — `src/core/Shifter.hpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.setSecondCycles()** (10 connections) — `src/io/Rtc.hpp`
- **.lineStartAt_()** (8 connections) — `src/core/Machine.hpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **kHblOff()** (8 connections) — `src/core/Machine.cpp`
- **Machine::beginFrame_()** (7 connections) — `src/core/Machine.cpp`
- **.videlGrid()** (7 connections) — `src/core/Shifter.hpp`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **.syncDsp()** (6 connections) — `src/core/Machine.hpp`
- **.timerBStartOfLine()** (6 connections) — `src/io/Mfp.hpp`
- **.rasterLines()** (6 connections) — `src/core/Shifter.hpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPosLine()** (5 connections) — `src/core/Machine.hpp`
- **.tbiTracked()** (5 connections) — `src/io/Mfp.hpp`
- **Shifter::beamLineActive()** (5 connections) — `src/core/VideoCounter.cpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **Shifter::wakestate()** (4 connections) — `src/core/VideoGlue.cpp`
- **.rtcSecondCycles_()** (3 connections) — `src/core/Machine.hpp`

## Relationships

- [Community 10](Community_10.md) (22 shared connections)
- [Community 6](Community_6.md) (22 shared connections)
- [Community 5](Community_5.md) (12 shared connections)
- [Community 62](Community_62.md) (8 shared connections)
- [Community 39](Community_39.md) (5 shared connections)
- [Community 91](Community_91.md) (5 shared connections)
- [Community 67](Community_67.md) (4 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 138](Community_138.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 298](Community_298.md) (1 shared connections)
- [Community 7](Community_7.md) (1 shared connections)

## Source Files

- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`
- `src/io/Mfp.hpp`
- `src/io/Rtc.hpp`

## Audit Trail

- EXTRACTED: 71 (51%)
- INFERRED: 67 (49%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*