# Community 212

> 30 nodes

## Key Concepts

- **.videl()** (24 connections) — `src/core/Bus.hpp`
- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **.nativeTiming()** (11 connections) — `src/core/Shifter.hpp`
- **.lineStartAt_()** (9 connections) — `src/core/Machine.hpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **.videlGrid()** (8 connections) — `src/core/Shifter.hpp`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **.timerBStartOfLine()** (6 connections) — `src/io/Mfp.hpp`
- **.rasterLines()** (6 connections) — `src/core/Shifter.hpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **.commitAnchor()** (5 connections) — `src/core/Shifter.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPosLine()** (5 connections) — `src/core/Machine.hpp`
- **Shifter::beamLineActive()** (5 connections) — `src/core/VideoCounter.cpp`
- **Shifter::commitScanline()** (5 connections) — `src/core/VideoCounter.cpp`
- **Shifter::geometry()** (5 connections) — `src/core/Shifter.cpp`
- **.liveLineLength()** (5 connections) — `src/core/Shifter.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **.videlVblAt()** (4 connections) — `src/core/Shifter.hpp`
- **.rdVidel()** (3 connections) — `src/core/Bus.hpp`
- **.videlLiveLines()** (3 connections) — `src/core/Shifter.hpp`
- **.videlStartLine()** (3 connections) — `src/core/Shifter.hpp`
- *... and 5 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (20 shared connections)
- [Community 6](Community_6.md) (17 shared connections)
- [Community 10](Community_10.md) (14 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 203](Community_203.md) (6 shared connections)
- [Community 46](Community_46.md) (5 shared connections)
- [Community 803](Community_803.md) (4 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 170](Community_170.md) (3 shared connections)
- [Community 714](Community_714.md) (3 shared connections)
- [Community 7](Community_7.md) (3 shared connections)
- [Community 319](Community_319.md) (3 shared connections)

## Source Files

- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 77 (51%)
- INFERRED: 75 (49%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*