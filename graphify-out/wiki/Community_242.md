# Community 242

> 37 nodes

## Key Concepts

- **.schedule()** (56 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (47 connections) — `src/core/Scheduler.hpp`
- **.resetHw()** (13 connections) — `src/io/Ikbd.hpp`
- **.catchUpCpuTx()** (12 connections) — `src/io/Ikbd.hpp`
- **Ikbd::bootRom()** (11 connections) — `src/io/Ikbd.cpp`
- **Écarts voulus — ne pas réaligner** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **Ikbd::debounceJoysticks()** (9 connections) — `src/io/Ikbd.cpp`
- **.ocfIndexAtOrBefore()** (8 connections) — `src/io/Ikbd.hpp`
- **.sendKeycodeJoystick()** (8 connections) — `src/io/Ikbd.hpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.bootRom()** (7 connections) — `src/io/Ikbd.hpp`
- **.clockSciRx()** (7 connections) — `src/io/Ikbd.hpp`
- **.sciWakeCleared()** (7 connections) — `src/io/Ikbd.hpp`
- **Ikbd::onMcuSlice()** (7 connections) — `src/io/IkbdMcu.cpp`
- **Ikbd::stopJoystickSampling()** (7 connections) — `src/io/Ikbd.cpp`
- **.ocfTick()** (6 connections) — `src/io/Ikbd.hpp`
- **.scheduleKeycodePoll()** (6 connections) — `src/io/Ikbd.hpp`
- **.armCrossbar()** (6 connections) — `src/core/Machine.hpp`
- **DmaSound::armFrameEnd()** (6 connections) — `src/core/DmaSound.cpp`
- **Ikbd::onTxEmpty()** (5 connections) — `src/io/Ikbd.cpp`
- **Ikbd::resetMcu()** (5 connections) — `src/io/IkbdMcu.cpp`
- **Ikbd::scheduleCpuTx()** (5 connections) — `src/io/Ikbd.cpp`
- **.advanceTx()** (4 connections) — `src/io/Ikbd.hpp`
- **.keycodeTenths()** (4 connections) — `src/io/Ikbd.hpp`
- *... and 12 more nodes in this community*

## Relationships

- [Community 194](Community_194.md) (44 shared connections)
- [Community 7](Community_7.md) (31 shared connections)
- [Community 6](Community_6.md) (24 shared connections)
- [Community 10](Community_10.md) (18 shared connections)
- [Community 505](Community_505.md) (11 shared connections)
- [Community 13](Community_13.md) (10 shared connections)
- [Community 25](Community_25.md) (10 shared connections)
- [Community 593](Community_593.md) (6 shared connections)
- [Community 244](Community_244.md) (6 shared connections)
- [Community 12](Community_12.md) (5 shared connections)
- [Community 64](Community_64.md) (4 shared connections)
- [Community 664](Community_664.md) (3 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `src/core/DmaSound.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Ikbd.cpp`
- `src/io/Ikbd.hpp`
- `src/io/IkbdMcu.cpp`
- `src/io/MidiAcia.cpp`

## Audit Trail

- EXTRACTED: 96 (38%)
- INFERRED: 158 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*