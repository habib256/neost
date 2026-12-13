# Community 142

> 60 nodes

## Key Concepts

- **.liveNow()** (101 connections) — `src/core/Scheduler.hpp`
- **.schedule()** (58 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (50 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **.setXsint()** (13 connections) — `src/core/DmaSound.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.setBlitterLine()** (10 connections) — `src/io/Mfp.hpp`
- **.reset()** (9 connections) — `src/core/DmaSound.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **.setJoystick()** (8 connections) — `src/io/Ikbd.hpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **.advanceMicrowire()** (7 connections) — `src/core/DmaSound.hpp`
- **.tbiLevelAt()** (7 connections) — `src/core/Machine.hpp`
- **.timerBEdgeCycle()** (7 connections) — `src/core/Machine.hpp`
- **.scheduleSerialRx()** (7 connections) — `src/io/Mfp.hpp`
- **.scheduleSerialTxHalfBits()** (7 connections) — `src/io/Mfp.hpp`
- *... and 35 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (64 shared connections)
- [Community 10](Community_10.md) (44 shared connections)
- [Community 7](Community_7.md) (39 shared connections)
- [Community 13](Community_13.md) (25 shared connections)
- [Community 187](Community_187.md) (24 shared connections)
- [Community 71](Community_71.md) (16 shared connections)
- [Community 614](Community_614.md) (14 shared connections)
- [Community 25](Community_25.md) (13 shared connections)
- [Community 183](Community_183.md) (12 shared connections)
- [Community 12](Community_12.md) (10 shared connections)
- [Community 214](Community_214.md) (10 shared connections)
- [Community 85](Community_85.md) (10 shared connections)

## Source Files

- `DEV.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/io/FalconIde.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/Mfp.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/machine_timer_b_aer_logic.cpp`

## Audit Trail

- EXTRACTED: 158 (31%)
- INFERRED: 353 (69%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*