# Community 59

> 95 nodes

## Key Concepts

- **EmuFiber** (40 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber.cpp** (29 connections) — `src/core/EmuFiber.cpp`
- **testStateLost()** (25 connections) — `tests/state_lost_logic.cpp`
- **.parkedInInstruction()** (18 connections) — `src/core/Machine.hpp`
- **impl_** (16 connections) — `src/core/EmuFiber.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **Machine::rollFrameInInstruction_()** (8 connections) — `src/core/Machine.cpp`
- **follow()** (8 connections) — `tests/hog_rig.hpp`
- **Machine::runFrame()** (7 connections) — `src/core/Machine.cpp`
- **unpark()** (7 connections) — `tests/hog_rig.hpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **.setFrameFiber()** (6 connections) — `src/core/Machine.hpp`
- **Machine::abortParked_()** (6 connections) — `src/core/Machine.cpp`
- **Machine::requestParkedAbort()** (6 connections) — `src/core/Machine.cpp`
- **park()** (6 connections) — `tests/hog_rig.hpp`
- **testStateRefusal()** (6 connections) — `tests/state_refusal_logic.cpp`
- **.resume()** (5 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber::supported()** (5 connections) — `src/core/EmuFiber.cpp`
- **.debugBreakHit()** (5 connections) — `src/core/Machine.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **emuFiberEnter()** (5 connections) — `src/core/EmuFiber.cpp`
- **bare()** (5 connections) — `tests/hog_rig.hpp`
- **boot()** (5 connections) — `tests/hog_rig.hpp`
- **Machine** (5 connections)
- *... and 70 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (36 shared connections)
- [Community 482](Community_482.md) (12 shared connections)
- [Community 653](Community_653.md) (8 shared connections)
- [Community 292](Community_292.md) (7 shared connections)
- [Community 550](Community_550.md) (4 shared connections)
- [Community 291](Community_291.md) (4 shared connections)
- [Community 214](Community_214.md) (4 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 230](Community_230.md) (4 shared connections)
- [Community 85](Community_85.md) (3 shared connections)
- [Community 153](Community_153.md) (2 shared connections)
- [Community 38](Community_38.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Blitter.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `tests/hog_rig.hpp`
- `tests/state_lost_logic.cpp`
- `tests/state_refusal_logic.cpp`

## Audit Trail

- EXTRACTED: 164 (67%)
- INFERRED: 80 (33%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*