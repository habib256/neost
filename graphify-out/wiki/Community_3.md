# Community 3

> 116 nodes

## Key Concepts

- **.liveNow()** (100 connections) — `src/core/Scheduler.hpp`
- **.hardReset()** (58 connections) — `src/core/Machine.hpp`
- **.schedule()** (56 connections) — `src/core/Scheduler.hpp`
- **.reconfigure()** (50 connections) — `src/core/Machine.hpp`
- **.rawCyclesUntil()** (50 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (47 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (44 connections) — `src/core/Machine.cpp`
- **.firingDue()** (22 connections) — `src/core/Scheduler.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.scheduleFrameEvents()** (18 connections) — `src/core/Machine.hpp`
- **.firmwareEventTime()** (18 connections) — `src/io/Ikbd.hpp`
- **Bus::peripheralReset()** (16 connections) — `src/core/Bus.cpp`
- **.scheduleTimerAt()** (15 connections) — `src/io/Mfp.hpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **.setXsint()** (14 connections) — `src/core/DmaSound.hpp`
- **.resetHw()** (13 connections) — `src/io/Ikbd.hpp`
- **Ikbd::onJoystickMonitor()** (13 connections) — `src/io/Ikbd.cpp`
- **Interruptions (MFP 68901)** (12 connections) — `docs/IMPLEMENTED.md`
- **.setJoystick()** (11 connections) — `src/io/Ikbd.hpp`
- **Ikbd::bootRom()** (11 connections) — `src/io/Ikbd.cpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Écarts voulus — ne pas réaligner** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.onTimerExpire()** (10 connections) — `src/io/Mfp.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- *... and 91 more nodes in this community*

## Relationships

- [Community 7](Community_7.md) (100 shared connections)
- [Community 6](Community_6.md) (95 shared connections)
- [Community 13](Community_13.md) (36 shared connections)
- [Community 505](Community_505.md) (35 shared connections)
- [Community 10](Community_10.md) (31 shared connections)
- [Community 244](Community_244.md) (29 shared connections)
- [Community 5](Community_5.md) (26 shared connections)
- [Community 49](Community_49.md) (25 shared connections)
- [Community 25](Community_25.md) (21 shared connections)
- [Community 14](Community_14.md) (19 shared connections)
- [Community 9](Community_9.md) (19 shared connections)
- [Community 756](Community_756.md) (17 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/steem-4.2.1/mfp_cpu_blitter.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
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

## Audit Trail

- EXTRACTED: 307 (33%)
- INFERRED: 616 (67%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*