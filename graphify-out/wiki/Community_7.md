# Community 7

> 298 nodes

## Key Concepts

- **Ikbd** (315 connections) — `src/io/Ikbd.hpp`
- **Ikbd.cpp** (94 connections) — `src/io/Ikbd.cpp`
- **Ikbd::dispatchCommand()** (26 connections) — `src/io/Ikbd.cpp`
- **IkbdMcu.cpp** (26 connections) — `src/io/IkbdMcu.cpp`
- **.firmwareEventTime()** (18 connections) — `src/io/Ikbd.hpp`
- **.rxFree()** (16 connections) — `src/io/Ikbd.hpp`
- **.receiveSerialByte()** (15 connections) — `src/io/Ikbd.hpp`
- **.armRx()** (14 connections) — `src/io/Ikbd.hpp`
- **7. IKBD / ACIA / MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (14 connections) — `docs/HATARI_MAPPING.md`
- **.keyEvent()** (13 connections) — `src/io/Ikbd.hpp`
- **.resetHw()** (13 connections) — `src/io/Ikbd.hpp`
- **.catchUpCpuTx()** (12 connections) — `src/io/Ikbd.hpp`
- **Ikbd::bootRom()** (11 connections) — `src/io/Ikbd.cpp`
- **Ikbd::sendAutoInput()** (11 connections) — `src/io/Ikbd.cpp`
- **.mouseEvent()** (10 connections) — `src/io/Ikbd.hpp`
- **.pushRxDelayed()** (10 connections) — `src/io/Ikbd.hpp`
- **.sendRelMousePacket()** (9 connections) — `src/io/Ikbd.hpp`
- **.trace()** (9 connections) — `src/io/Ikbd.hpp`
- **Ikbd::debounceJoysticks()** (9 connections) — `src/io/Ikbd.cpp`
- **Ikbd::onRxDeliver()** (9 connections) — `src/io/Ikbd.cpp`
- **.customWriteDispatch()** (8 connections) — `src/io/Ikbd.hpp`
- **.ocfIndexAtOrBefore()** (8 connections) — `src/io/Ikbd.hpp`
- **.pushRx()** (8 connections) — `src/io/Ikbd.hpp`
- **.sendKeycodeJoystick()** (8 connections) — `src/io/Ikbd.hpp`
- **Ikbd::onResetResponse()** (8 connections) — `src/io/Ikbd.cpp`
- *... and 273 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (63 shared connections)
- [Community 52](Community_52.md) (34 shared connections)
- [Community 558](Community_558.md) (10 shared connections)
- [Community 727](Community_727.md) (8 shared connections)
- [Community 428](Community_428.md) (6 shared connections)
- [Community 25](Community_25.md) (6 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 541](Community_541.md) (5 shared connections)
- [Community 899](Community_899.md) (5 shared connections)
- [Community 205](Community_205.md) (4 shared connections)
- [Community 767](Community_767.md) (4 shared connections)
- [Community 557](Community_557.md) (4 shared connections)

## Source Files

- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/LLE_HLE.md`
- `src/core/Machine.cpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `tests/ikbd_held_logic.cpp`
- `tests/ikbd_output_capacity_logic.cpp`
- `tests/ikbd_pause_logic.cpp`

## Audit Trail

- EXTRACTED: 553 (74%)
- INFERRED: 198 (26%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*