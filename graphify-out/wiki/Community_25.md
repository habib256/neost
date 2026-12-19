# Community 25

> 107 nodes

## Key Concepts

- **.liveNow()** (103 connections) — `src/core/Scheduler.hpp`
- **MidiAcia** (63 connections) — `src/io/MidiAcia.hpp`
- **.schedule()** (58 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (50 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.firingDue()** (24 connections) — `src/core/Scheduler.hpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.setRxSource()** (12 connections) — `src/io/MidiAcia.hpp`
- **.write8()** (12 connections) — `src/io/MidiAcia.hpp`
- **.reset()** (12 connections) — `src/io/MidiAcia.hpp`
- **Interruptions (MFP 68901)** (12 connections) — `docs/IMPLEMENTED.md`
- **.onTimerExpire()** (10 connections) — `src/io/Mfp.hpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **.setJoystick()** (9 connections) — `src/io/Ikbd.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **.advanceTx()** (9 connections) — `src/io/MidiAcia.hpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.runMcu()** (7 connections) — `src/io/Ikbd.hpp`
- **DmaSound::onFetchEvent()** (7 connections) — `src/core/DmaSound.cpp`
- **Ikbd::onAutoSend()** (7 connections) — `src/io/Ikbd.cpp`
- **Ikbd::onMcuSlice()** (7 connections) — `src/io/IkbdMcu.cpp`
- **Ikbd::stopJoystickSampling()** (7 connections) — `src/io/Ikbd.cpp`
- *... and 82 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (58 shared connections)
- [Community 7](Community_7.md) (56 shared connections)
- [Community 419](Community_419.md) (35 shared connections)
- [Community 10](Community_10.md) (32 shared connections)
- [Community 13](Community_13.md) (25 shared connections)
- [Community 85](Community_85.md) (19 shared connections)
- [Community 714](Community_714.md) (14 shared connections)
- [Community 545](Community_545.md) (14 shared connections)
- [Community 19](Community_19.md) (13 shared connections)
- [Community 71](Community_71.md) (11 shared connections)
- [Community 405](Community_405.md) (8 shared connections)
- [Community 292](Community_292.md) (8 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `src/audio/MidiOutHost.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/gui/App.cpp`
- `src/headless/Server.cpp`
- `src/io/FalconIde.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/Mfp.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`
- `src/io/Ncr5380.hpp`

## Audit Trail

- EXTRACTED: 222 (38%)
- INFERRED: 368 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*