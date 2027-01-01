# Community 7

> 346 nodes

## Key Concepts

- **Ikbd** (315 connections) — `src/io/Ikbd.hpp`
- **.liveNow()** (102 connections) — `src/core/Scheduler.hpp`
- **Ikbd.cpp** (94 connections) — `src/io/Ikbd.cpp`
- **.hardReset()** (58 connections) — `src/core/Machine.hpp`
- **.schedule()** (56 connections) — `src/core/Scheduler.hpp`
- **.rawCyclesUntil()** (50 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (47 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (44 connections) — `src/core/Machine.cpp`
- **Ikbd::dispatchCommand()** (26 connections) — `src/io/Ikbd.cpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **.firingDue()** (22 connections) — `src/core/Scheduler.hpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.scheduleFrameEvents()** (18 connections) — `src/core/Machine.hpp`
- **.nowCyc()** (18 connections) — `src/io/Fdc.hpp`
- **.firmwareEventTime()** (18 connections) — `src/io/Ikbd.hpp`
- **.rxFree()** (16 connections) — `src/io/Ikbd.hpp`
- **.receiveSerialByte()** (15 connections) — `src/io/Ikbd.hpp`
- **.setXsint()** (14 connections) — `src/core/DmaSound.hpp`
- **.armRx()** (14 connections) — `src/io/Ikbd.hpp`
- **7. IKBD / ACIA / MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`** (14 connections) — `docs/HATARI_MAPPING.md`
- **.keyEvent()** (13 connections) — `src/io/Ikbd.hpp`
- **.resetHw()** (13 connections) — `src/io/Ikbd.hpp`
- **Ikbd::onJoystickMonitor()** (13 connections) — `src/io/Ikbd.cpp`
- **.catchUpCpuTx()** (12 connections) — `src/io/Ikbd.hpp`
- **ACIA, IKBD et MIDI — écarts voulus (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 321 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (76 shared connections)
- [Community 52](Community_52.md) (52 shared connections)
- [Community 647](Community_647.md) (41 shared connections)
- [Community 13](Community_13.md) (40 shared connections)
- [Community 12](Community_12.md) (26 shared connections)
- [Community 10](Community_10.md) (25 shared connections)
- [Community 899](Community_899.md) (22 shared connections)
- [Community 25](Community_25.md) (18 shared connections)
- [Community 558](Community_558.md) (16 shared connections)
- [Community 244](Community_244.md) (16 shared connections)
- [Community 242](Community_242.md) (16 shared connections)
- [Community 5](Community_5.md) (15 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/LLE_HLE.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/Mfp.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.cpp`
- `src/io/MidiAcia.hpp`

## Audit Trail

- EXTRACTED: 698 (53%)
- INFERRED: 625 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*