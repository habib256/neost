# Community 383

> 87 nodes

## Key Concepts

- **.liveNow()** (97 connections) — `src/core/Scheduler.hpp`
- **.schedule()** (55 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (48 connections) — `src/core/Scheduler.hpp`
- **.firingDue()** (23 connections) — `src/core/Scheduler.hpp`
- **Rig** (16 connections) — `tests/ikbd_monitor_logic.cpp`
- **Rig** (12 connections) — `tests/ikbd_autosend_logic.cpp`
- **Rig** (12 connections) — `tests/ikbd_sci_reset_logic.cpp`
- **Interruptions (MFP 68901)** (12 connections) — `docs/IMPLEMENTED.md`
- **Rig** (11 connections) — `tests/dmasound_microwire_timing_logic.cpp`
- **Ikbd::onJoystickMonitor()** (11 connections) — `src/io/Ikbd.cpp`
- **.onVbl()** (10 connections) — `src/io/Ikbd.hpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Rig** (9 connections) — `tests/mfp_internal_loopback_logic.cpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.scheduleSerialRx()** (7 connections) — `src/io/Mfp.hpp`
- **.scheduleSerialTxHalfBits()** (7 connections) — `src/io/Mfp.hpp`
- **Ikbd::stopJoystickSampling()** (7 connections) — `src/io/Ikbd.cpp`
- **Mfp::onSerialRxEvent()** (7 connections) — `src/io/Mfp.cpp`
- **.armCrossbar()** (6 connections) — `src/core/Machine.hpp`
- **DmaSound::armFrameEnd()** (6 connections) — `src/core/DmaSound.cpp`
- **Ikbd::onAutoSend()** (6 connections) — `src/io/Ikbd.cpp`
- **.sendAutoInput()** (5 connections) — `src/io/Ikbd.hpp`
- **.finish()** (5 connections) — `tests/mfp_internal_loopback_logic.cpp`
- **Ikbd::onTxEmpty()** (5 connections) — `src/io/Ikbd.cpp`
- *... and 62 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (49 shared connections)
- [Community 39](Community_39.md) (42 shared connections)
- [Community 7](Community_7.md) (42 shared connections)
- [Community 10](Community_10.md) (28 shared connections)
- [Community 4](Community_4.md) (19 shared connections)
- [Community 88](Community_88.md) (19 shared connections)
- [Community 115](Community_115.md) (13 shared connections)
- [Community 25](Community_25.md) (10 shared connections)
- [Community 12](Community_12.md) (9 shared connections)
- [Community 37](Community_37.md) (8 shared connections)
- [Community 327](Community_327.md) (7 shared connections)
- [Community 85](Community_85.md) (6 shared connections)

## Source Files

- `docs/IMPLEMENTED.md`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/net/HayesModem.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/ikbd_autosend_logic.cpp`
- `tests/ikbd_monitor_logic.cpp`
- `tests/ikbd_sci_reset_logic.cpp`
- `tests/mfp_internal_loopback_logic.cpp`

## Audit Trail

- EXTRACTED: 144 (33%)
- INFERRED: 288 (67%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*