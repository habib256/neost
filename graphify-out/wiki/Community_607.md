# Community 607

> 61 nodes

## Key Concepts

- **.liveNow()** (97 connections) — `src/core/Scheduler.hpp`
- **.schedule()** (55 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (48 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.scheduleFrameEvents()** (15 connections) — `src/core/Machine.hpp`
- **.setXsint()** (13 connections) — `src/core/DmaSound.hpp`
- **Interruptions (MFP 68901)** (12 connections) — `docs/IMPLEMENTED.md`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **Rig** (9 connections) — `tests/mfp_internal_loopback_logic.cpp`
- **.reset()** (9 connections) — `src/core/DmaSound.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.advanceMicrowire()** (7 connections) — `src/core/DmaSound.hpp`
- **.setJoystick()** (7 connections) — `src/io/Ikbd.hpp`
- **.tbiLevelAt()** (7 connections) — `src/core/Machine.hpp`
- **.timerBEdgeCycle()** (7 connections) — `src/core/Machine.hpp`
- **.scheduleSerialRx()** (7 connections) — `src/io/Mfp.hpp`
- **.scheduleSerialTxHalfBits()** (7 connections) — `src/io/Mfp.hpp`
- **.Rig()** (7 connections) — `tests/machine_timer_b_aer_logic.cpp`
- **Ikbd::stopJoystickSampling()** (7 connections) — `src/io/Ikbd.cpp`
- *... and 36 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (62 shared connections)
- [Community 10](Community_10.md) (39 shared connections)
- [Community 7](Community_7.md) (32 shared connections)
- [Community 627](Community_627.md) (26 shared connections)
- [Community 25](Community_25.md) (13 shared connections)
- [Community 36](Community_36.md) (12 shared connections)
- [Community 18](Community_18.md) (12 shared connections)
- [Community 189](Community_189.md) (11 shared connections)
- [Community 12](Community_12.md) (10 shared connections)
- [Community 170](Community_170.md) (10 shared connections)
- [Community 176](Community_176.md) (9 shared connections)
- [Community 41](Community_41.md) (9 shared connections)

## Source Files

- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Scheduler.hpp`
- `src/io/FalconIde.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/Ncr5380.hpp`
- `tests/machine_fdc_media_vbl_logic.cpp`
- `tests/machine_timer_b_aer_logic.cpp`
- `tests/mfp_internal_loopback_logic.cpp`

## Audit Trail

- EXTRACTED: 141 (29%)
- INFERRED: 347 (71%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*