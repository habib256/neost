# Community 182

> 24 nodes

## Key Concepts

- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **.nativeTiming()** (11 connections) — `src/core/Shifter.hpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.lineStartAt_()** (9 connections) — `src/core/Machine.hpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **.videlGrid()** (8 connections) — `src/core/Shifter.hpp`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **.timerBStartOfLine()** (6 connections) — `src/io/Mfp.hpp`
- **.rasterLines()** (6 connections) — `src/core/Shifter.hpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPosLine()** (5 connections) — `src/core/Machine.hpp`
- **Shifter::beamLineActive()** (5 connections) — `src/core/VideoCounter.cpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **.videlVblAt()** (4 connections) — `src/core/Shifter.hpp`
- **.endTimeslice()** (3 connections) — `src/core/Cpu68k.hpp`
- **.videlLiveLines()** (3 connections) — `src/core/Shifter.hpp`
- **.videlStartLine()** (3 connections) — `src/core/Shifter.hpp`
- **.retimeVidelLine_()** (2 connections) — `src/core/Machine.hpp`
- **.setWakeState()** (2 connections) — `src/core/Shifter.hpp`
- **.lastRunFrames()** (2 connections) — `src/core/Machine.hpp`

## Relationships

- [Community 10](Community_10.md) (24 shared connections)
- [Community 5](Community_5.md) (17 shared connections)
- [Community 6](Community_6.md) (9 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 383](Community_383.md) (5 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 803](Community_803.md) (3 shared connections)
- [Community 46](Community_46.md) (3 shared connections)
- [Community 70](Community_70.md) (3 shared connections)
- [Community 592](Community_592.md) (2 shared connections)
- [Community 272](Community_272.md) (2 shared connections)
- [Community 405](Community_405.md) (2 shared connections)

## Source Files

- `DEV.md`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 60 (45%)
- INFERRED: 74 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*