# Community 7

> 301 nodes

## Key Concepts

- **Ikbd** (315 connections) — `src/io/Ikbd.hpp`
- **Ikbd.cpp** (94 connections) — `src/io/Ikbd.cpp`
- **.schedule()** (56 connections) — `src/core/Scheduler.hpp`
- **Ikbd::dispatchCommand()** (26 connections) — `src/io/Ikbd.cpp`
- **IkbdMcu.cpp** (26 connections) — `src/io/IkbdMcu.cpp`
- **.firingDue()** (22 connections) — `src/core/Scheduler.hpp`
- **.firmwareEventTime()** (18 connections) — `src/io/Ikbd.hpp`
- **.receiveSerialByte()** (15 connections) — `src/io/Ikbd.hpp`
- **.rxFree()** (15 connections) — `src/io/Ikbd.hpp`
- **.armRx()** (14 connections) — `src/io/Ikbd.hpp`
- **.keyEvent()** (13 connections) — `src/io/Ikbd.hpp`
- **.resetHw()** (13 connections) — `src/io/Ikbd.hpp`
- **Ikbd::onJoystickMonitor()** (13 connections) — `src/io/Ikbd.cpp`
- **.catchUpCpuTx()** (12 connections) — `src/io/Ikbd.hpp`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (12 connections) — `docs/HATARI_MAPPING.md`
- **.setJoystick()** (11 connections) — `src/io/Ikbd.hpp`
- **Ikbd::bootRom()** (11 connections) — `src/io/Ikbd.cpp`
- **Ikbd::sendAutoInput()** (11 connections) — `src/io/Ikbd.cpp`
- **Écarts voulus — ne pas réaligner** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.mouseEvent()** (10 connections) — `src/io/Ikbd.hpp`
- **.pushRxDelayed()** (10 connections) — `src/io/Ikbd.hpp`
- **.sendRelMousePacket()** (9 connections) — `src/io/Ikbd.hpp`
- **.trace()** (9 connections) — `src/io/Ikbd.hpp`
- **Fdc::falconScsiDma()** (9 connections) — `src/io/Fdc.cpp`
- **Ikbd::debounceJoysticks()** (9 connections) — `src/io/Ikbd.cpp`
- *... and 276 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (54 shared connections)
- [Community 505](Community_505.md) (35 shared connections)
- [Community 12](Community_12.md) (15 shared connections)
- [Community 454](Community_454.md) (10 shared connections)
- [Community 899](Community_899.md) (9 shared connections)
- [Community 558](Community_558.md) (8 shared connections)
- [Community 25](Community_25.md) (8 shared connections)
- [Community 382](Community_382.md) (6 shared connections)
- [Community 428](Community_428.md) (5 shared connections)
- [Community 38](Community_38.md) (5 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 67](Community_67.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/LLE_HLE.md`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/Mfp.hpp`
- `tests/ikbd_held_logic.cpp`
- `tests/ikbd_output_capacity_logic.cpp`
- `tests/ikbd_pause_logic.cpp`

## Audit Trail

- EXTRACTED: 568 (67%)
- INFERRED: 283 (33%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*