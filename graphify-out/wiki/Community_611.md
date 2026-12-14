# Community 611

> 66 nodes

## Key Concepts

- **.schedule()** (58 connections) — `src/core/Scheduler.hpp`
- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (50 connections) — `src/core/Scheduler.hpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **testMfpGpipComposite()** (10 connections) — `tests/mfp_gpip_composite_logic.cpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.setXsintLine()** (7 connections) — `src/io/Mfp.hpp`
- **Ikbd::stopJoystickSampling()** (7 connections) — `src/io/Ikbd.cpp`
- **.armCrossbar()** (6 connections) — `src/core/Machine.hpp`
- **DmaSound::armFrameEnd()** (6 connections) — `src/core/DmaSound.cpp`
- **3. MFP 68901 (mfp.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.setMfp()** (5 connections) — `src/core/DmaSound.hpp`
- **.updateTimers()** (5 connections) — `src/io/Mfp.hpp`
- **Ikbd::resetMcu()** (5 connections) — `src/io/IkbdMcu.cpp`
- **Ikbd::scheduleCpuTx()** (5 connections) — `src/io/Ikbd.cpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **FalconIde::reschedule()** (4 connections) — `src/io/FalconIde.cpp`
- **.setHasDmaSound()** (4 connections) — `src/io/Mfp.hpp`
- **MidiAcia::armTx()** (4 connections) — `src/io/MidiAcia.cpp`
- *... and 41 more nodes in this community*

## Relationships

- [Community 24](Community_24.md) (36 shared connections)
- [Community 6](Community_6.md) (34 shared connections)
- [Community 7](Community_7.md) (25 shared connections)
- [Community 10](Community_10.md) (15 shared connections)
- [Community 13](Community_13.md) (13 shared connections)
- [Community 71](Community_71.md) (9 shared connections)
- [Community 451](Community_451.md) (6 shared connections)
- [Community 27](Community_27.md) (6 shared connections)
- [Community 85](Community_85.md) (6 shared connections)
- [Community 25](Community_25.md) (5 shared connections)
- [Community 79](Community_79.md) (5 shared connections)
- [Community 127](Community_127.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CASE_STUDIES.md`
- `docs/HATARI_MAPPING.md`
- `docs/PERFORMANCE.md`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/FalconIde.cpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `tests/mfp_gpip_composite_logic.cpp`

## Audit Trail

- EXTRACTED: 132 (45%)
- INFERRED: 162 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*