# Community 7

> 303 nodes

## Key Concepts

- **Ikbd** (303 connections) — `src/io/Ikbd.hpp`
- **Ikbd.cpp** (90 connections) — `src/io/Ikbd.cpp`
- **.schedule()** (60 connections) — `src/core/Scheduler.hpp`
- **.read8()** (28 connections) — `src/io/Ikbd.hpp`
- **Ikbd::dispatchCommand()** (26 connections) — `src/io/Ikbd.cpp`
- **.firingDue()** (24 connections) — `src/core/Scheduler.hpp`
- **.nowCyc()** (18 connections) — `src/io/Fdc.hpp`
- **.firmwareEventTime()** (17 connections) — `src/io/Ikbd.hpp`
- **.receiveSerialByte()** (15 connections) — `src/io/Ikbd.hpp`
- **.armRx()** (14 connections) — `src/io/Ikbd.hpp`
- **.rxFree()** (14 connections) — `src/io/Ikbd.hpp`
- **.keyEvent()** (13 connections) — `src/io/Ikbd.hpp`
- **.resetHw()** (13 connections) — `src/io/Ikbd.hpp`
- **.catchUpCpuTx()** (12 connections) — `src/io/Ikbd.hpp`
- **Ikbd::onJoystickMonitor()** (11 connections) — `src/io/Ikbd.cpp`
- **.mouseEvent()** (10 connections) — `src/io/Ikbd.hpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Ikbd::sendAutoInput()** (10 connections) — `src/io/Ikbd.cpp`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (10 connections) — `docs/HATARI_MAPPING.md`
- **.pushRxDelayed()** (9 connections) — `src/io/Ikbd.hpp`
- **.sendRelMousePacket()** (9 connections) — `src/io/Ikbd.hpp`
- **.setJoystick()** (9 connections) — `src/io/Ikbd.hpp`
- **.trace()** (9 connections) — `src/io/Ikbd.hpp`
- **Fdc::falconScsiDma()** (9 connections) — `src/io/Fdc.cpp`
- *... and 278 more nodes in this community*

## Relationships

- [Community 593](Community_593.md) (52 shared connections)
- [Community 13](Community_13.md) (30 shared connections)
- [Community 12](Community_12.md) (25 shared connections)
- [Community 6](Community_6.md) (20 shared connections)
- [Community 604](Community_604.md) (15 shared connections)
- [Community 25](Community_25.md) (8 shared connections)
- [Community 415](Community_415.md) (7 shared connections)
- [Community 24](Community_24.md) (7 shared connections)
- [Community 71](Community_71.md) (7 shared connections)
- [Community 899](Community_899.md) (6 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 428](Community_428.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/LLE_HLE.md`
- `packaging/android/README.md`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `tests/ikbd_held_logic.cpp`
- `tests/ikbd_output_capacity_logic.cpp`
- `tests/ikbd_pause_logic.cpp`

## Audit Trail

- EXTRACTED: 546 (63%)
- INFERRED: 314 (37%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*