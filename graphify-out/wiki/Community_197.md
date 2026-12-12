# Community 197

> 75 nodes

## Key Concepts

- **.liveNow()** (97 connections) — `src/core/Scheduler.hpp`
- **.schedule()** (55 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.now()** (36 connections) — `src/core/Scheduler.hpp`
- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **.firingDue()** (23 connections) — `src/core/Scheduler.hpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (17 connections) — `DEV.md`
- **testBlitterRmw()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **.setXsint()** (13 connections) — `src/core/DmaSound.hpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **Audit Hatari, 5ᵉ passe : statuts remis en phase, chantiers Super Hang-On et Rick Dangerous (2026-07-07, complétée le 2026-07-08)** (12 connections) — `CHANGELOG.md`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.reset()** (9 connections) — `src/core/DmaSound.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.lineStartAt_()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **.hblankAt()** (9 connections) — `src/io/Mfp.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- *... and 50 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (64 shared connections)
- [Community 7](Community_7.md) (37 shared connections)
- [Community 37](Community_37.md) (36 shared connections)
- [Community 10](Community_10.md) (33 shared connections)
- [Community 13](Community_13.md) (29 shared connections)
- [Community 215](Community_215.md) (20 shared connections)
- [Community 191](Community_191.md) (17 shared connections)
- [Community 5](Community_5.md) (15 shared connections)
- [Community 25](Community_25.md) (15 shared connections)
- [Community 558](Community_558.md) (14 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 71](Community_71.md) (13 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/Blitter.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/io/FalconIde.cpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/machine_timer_b_aer_logic.cpp`

## Audit Trail

- EXTRACTED: 188 (30%)
- INFERRED: 431 (70%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*