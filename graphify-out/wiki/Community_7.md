# Community 7

> 320 nodes

## Key Concepts

- **Ikbd** (301 connections) — `src/io/Ikbd.hpp`
- **.liveNow()** (103 connections) — `src/core/Scheduler.hpp`
- **Ikbd.cpp** (91 connections) — `src/io/Ikbd.cpp`
- **.hardReset()** (60 connections) — `src/core/Machine.hpp`
- **.schedule()** (58 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (50 connections) — `src/core/Scheduler.hpp`
- **Ikbd::dispatchCommand()** (26 connections) — `src/io/Ikbd.cpp`
- **.firingDue()** (24 connections) — `src/core/Scheduler.hpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **.firmwareEventTime()** (17 connections) — `src/io/Ikbd.hpp`
- **.receiveSerialByte()** (15 connections) — `src/io/Ikbd.hpp`
- **.setXsint()** (14 connections) — `src/core/DmaSound.hpp`
- **.armRx()** (14 connections) — `src/io/Ikbd.hpp`
- **.rxFree()** (14 connections) — `src/io/Ikbd.hpp`
- **.keyEvent()** (13 connections) — `src/io/Ikbd.hpp`
- **.resetHw()** (13 connections) — `src/io/Ikbd.hpp`
- **.catchUpCpuTx()** (12 connections) — `src/io/Ikbd.hpp`
- **Interruptions (MFP 68901)** (12 connections) — `docs/IMPLEMENTED.md`
- **Ikbd::onJoystickMonitor()** (11 connections) — `src/io/Ikbd.cpp`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.mouseEvent()** (10 connections) — `src/io/Ikbd.hpp`
- **.onTimerExpire()** (10 connections) — `src/io/Mfp.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Ikbd::sendAutoInput()** (10 connections) — `src/io/Ikbd.cpp`
- *... and 295 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (74 shared connections)
- [Community 419](Community_419.md) (43 shared connections)
- [Community 13](Community_13.md) (37 shared connections)
- [Community 592](Community_592.md) (27 shared connections)
- [Community 10](Community_10.md) (23 shared connections)
- [Community 405](Community_405.md) (22 shared connections)
- [Community 85](Community_85.md) (18 shared connections)
- [Community 25](Community_25.md) (17 shared connections)
- [Community 24](Community_24.md) (15 shared connections)
- [Community 447](Community_447.md) (13 shared connections)
- [Community 5](Community_5.md) (11 shared connections)
- [Community 36](Community_36.md) (10 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/Mfp.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`
- `tests/ikbd_held_logic.cpp`
- `tests/ikbd_output_capacity_logic.cpp`
- `tests/ikbd_pause_logic.cpp`

## Audit Trail

- EXTRACTED: 607 (54%)
- INFERRED: 512 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*