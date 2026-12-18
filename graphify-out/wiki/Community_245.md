# Community 245

> 74 nodes

## Key Concepts

- **.liveNow()** (103 connections) — `src/core/Scheduler.hpp`
- **.schedule()** (58 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (50 connections) — `src/core/Scheduler.hpp`
- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **.firingDue()** (24 connections) — `src/core/Scheduler.hpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.serialize()** (15 connections) — `src/core/DmaSound.hpp`
- **.setXsint()** (14 connections) — `src/core/DmaSound.hpp`
- **Interruptions (MFP 68901)** (12 connections) — `docs/IMPLEMENTED.md`
- **Rig** (11 connections) — `tests/dmasound_mono_logic.cpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **.onTimerExpire()** (10 connections) — `src/io/Mfp.hpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.reset()** (10 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (9 connections) — `src/core/DmaSound.hpp`
- **.setJoystick()** (9 connections) — `src/io/Ikbd.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **.hblankAt()** (9 connections) — `src/io/Mfp.hpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.advanceMicrowire()** (7 connections) — `src/core/DmaSound.hpp`
- *... and 49 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (69 shared connections)
- [Community 7](Community_7.md) (48 shared connections)
- [Community 13](Community_13.md) (42 shared connections)
- [Community 10](Community_10.md) (41 shared connections)
- [Community 592](Community_592.md) (38 shared connections)
- [Community 85](Community_85.md) (17 shared connections)
- [Community 25](Community_25.md) (15 shared connections)
- [Community 466](Community_466.md) (14 shared connections)
- [Community 71](Community_71.md) (12 shared connections)
- [Community 95](Community_95.md) (11 shared connections)
- [Community 27](Community_27.md) (8 shared connections)
- [Community 233](Community_233.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/core/YM2149.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/Mfp.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`
- `tests/dmasound_mono_logic.cpp`

## Audit Trail

- EXTRACTED: 166 (30%)
- INFERRED: 386 (70%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*