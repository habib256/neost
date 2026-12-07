# Community 23

> 81 nodes

## Key Concepts

- **.liveNow()** (97 connections) — `src/core/Scheduler.hpp`
- **.schedule()** (55 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **Machine::onHbl()** (21 connections) — `src/core/Machine.cpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **.scheduleFrameEvents()** (15 connections) — `src/core/Machine.hpp`
- **.setXsint()** (13 connections) — `src/core/DmaSound.hpp`
- **.runTo()** (11 connections) — `src/core/Crossbar.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **.nativeTiming()** (11 connections) — `src/core/Shifter.hpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.reset()** (10 connections) — `src/io/MidiAcia.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **Machine::syncDsp()** (9 connections) — `src/core/Machine.cpp`
- **.lineStartAt_()** (8 connections) — `src/core/Machine.hpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **Machine::finalizeFrame_()** (8 connections) — `src/core/Machine.cpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- *... and 56 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (65 shared connections)
- [Community 10](Community_10.md) (64 shared connections)
- [Community 7](Community_7.md) (33 shared connections)
- [Community 13](Community_13.md) (28 shared connections)
- [Community 327](Community_327.md) (25 shared connections)
- [Community 5](Community_5.md) (20 shared connections)
- [Community 37](Community_37.md) (16 shared connections)
- [Community 25](Community_25.md) (14 shared connections)
- [Community 54](Community_54.md) (11 shared connections)
- [Community 14](Community_14.md) (10 shared connections)
- [Community 18](Community_18.md) (9 shared connections)
- [Community 27](Community_27.md) (8 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`
- `src/io/FalconIde.cpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`

## Audit Trail

- EXTRACTED: 208 (35%)
- INFERRED: 385 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*