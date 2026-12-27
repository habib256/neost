# Community 65

> 100 nodes

## Key Concepts

- **EmuFiber** (40 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber.cpp** (29 connections) — `src/core/EmuFiber.cpp`
- **testStateLost()** (25 connections) — `tests/state_lost_logic.cpp`
- **.parkedInInstruction()** (22 connections) — `src/core/Machine.hpp`
- **impl_** (16 connections) — `src/core/EmuFiber.hpp`
- **Machine::runFrame()** (10 connections) — `src/core/Machine.cpp`
- **follow()** (8 connections) — `tests/hog_rig.hpp`
- **unpark()** (7 connections) — `tests/hog_rig.hpp`
- **.setFrameFiber()** (6 connections) — `src/core/Machine.hpp`
- **Machine::abortParked_()** (6 connections) — `src/core/Machine.cpp`
- **Machine::requestParkedAbort()** (6 connections) — `src/core/Machine.cpp`
- **park()** (6 connections) — `tests/hog_rig.hpp`
- **isLoad()** (6 connections) — `tests/state_lost_logic.cpp`
- **isRollback()** (6 connections) — `tests/state_lost_logic.cpp`
- **provoke()** (6 connections) — `tests/state_lost_logic.cpp`
- **testStateRefusal()** (6 connections) — `tests/state_refusal_logic.cpp`
- **How** (5 connections) — `tests/state_lost_logic.cpp`
- **.resume()** (5 connections) — `src/core/EmuFiber.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.backup()** (5 connections) — `src/core/StateArchive.hpp`
- **emuFiberEnter()** (5 connections) — `src/core/EmuFiber.cpp`
- **bare()** (5 connections) — `tests/hog_rig.hpp`
- **boot()** (5 connections) — `tests/hog_rig.hpp`
- **Machine** (5 connections)
- **EmuFiber::supported()** (4 connections) — `src/core/EmuFiber.cpp`
- *... and 75 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (25 shared connections)
- [Community 604](Community_604.md) (16 shared connections)
- [Community 292](Community_292.md) (10 shared connections)
- [Community 85](Community_85.md) (5 shared connections)
- [Community 757](Community_757.md) (4 shared connections)
- [Community 120](Community_120.md) (4 shared connections)
- [Community 143](Community_143.md) (3 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 49](Community_49.md) (2 shared connections)
- [Community 64](Community_64.md) (2 shared connections)
- [Community 593](Community_593.md) (2 shared connections)
- [Community 54](Community_54.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Blitter.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/StateArchive.hpp`
- `tests/hog_rig.hpp`
- `tests/state_lost_logic.cpp`
- `tests/state_refusal_logic.cpp`

## Audit Trail

- EXTRACTED: 161 (67%)
- INFERRED: 78 (33%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*