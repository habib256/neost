# Community 7

> 302 nodes

## Key Concepts

- **Ikbd** (301 connections) — `src/io/Ikbd.hpp`
- **Ikbd.cpp** (91 connections) — `src/io/Ikbd.cpp`
- **.schedule()** (58 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (50 connections) — `src/core/Scheduler.hpp`
- **Ikbd::dispatchCommand()** (26 connections) — `src/io/Ikbd.cpp`
- **.firmwareEventTime()** (17 connections) — `src/io/Ikbd.hpp`
- **.receiveSerialByte()** (15 connections) — `src/io/Ikbd.hpp`
- **.armRx()** (14 connections) — `src/io/Ikbd.hpp`
- **.rxFree()** (14 connections) — `src/io/Ikbd.hpp`
- **.keyEvent()** (13 connections) — `src/io/Ikbd.hpp`
- **.resetHw()** (13 connections) — `src/io/Ikbd.hpp`
- **.catchUpCpuTx()** (12 connections) — `src/io/Ikbd.hpp`
- **Ikbd::onJoystickMonitor()** (11 connections) — `src/io/Ikbd.cpp`
- **7. IKBD / ACIA / MIDI (acia.c, ikbd.c, midi.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.mouseEvent()** (10 connections) — `src/io/Ikbd.hpp`
- **Ikbd::bootRom()** (10 connections) — `src/io/Ikbd.cpp`
- **Ikbd::sendAutoInput()** (10 connections) — `src/io/Ikbd.cpp`
- **Écarts voulus — ne pas réaligner** (10 connections) — `docs/HATARI_DIVERGENCES.md`
- **.pushRxDelayed()** (9 connections) — `src/io/Ikbd.hpp`
- **.sendRelMousePacket()** (9 connections) — `src/io/Ikbd.hpp`
- **.setJoystick()** (9 connections) — `src/io/Ikbd.hpp`
- **.trace()** (9 connections) — `src/io/Ikbd.hpp`
- **Ikbd::onRxDeliver()** (9 connections) — `src/io/Ikbd.cpp`
- **.bootRom()** (8 connections) — `src/io/Ikbd.hpp`
- **.customWriteDispatch()** (8 connections) — `src/io/Ikbd.hpp`
- *... and 277 more nodes in this community*

## Relationships

- [Community 592](Community_592.md) (46 shared connections)
- [Community 6](Community_6.md) (40 shared connections)
- [Community 757](Community_757.md) (17 shared connections)
- [Community 10](Community_10.md) (14 shared connections)
- [Community 13](Community_13.md) (14 shared connections)
- [Community 405](Community_405.md) (13 shared connections)
- [Community 447](Community_447.md) (13 shared connections)
- [Community 25](Community_25.md) (13 shared connections)
- [Community 85](Community_85.md) (9 shared connections)
- [Community 95](Community_95.md) (8 shared connections)
- [Community 71](Community_71.md) (8 shared connections)
- [Community 292](Community_292.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/gui/App.cpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/MidiAcia.cpp`
- `tests/ikbd_held_logic.cpp`
- `tests/ikbd_output_capacity_logic.cpp`
- `tests/ikbd_pause_logic.cpp`
- `tests/ikbd_response_logic.cpp`

## Audit Trail

- EXTRACTED: 541 (64%)
- INFERRED: 302 (36%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*