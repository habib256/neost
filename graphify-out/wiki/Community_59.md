# Community 59

> 83 nodes

## Key Concepts

- **EmuFiber** (40 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber.cpp** (29 connections) — `src/core/EmuFiber.cpp`
- **.parkedInInstruction()** (18 connections) — `src/core/Machine.hpp`
- **impl_** (16 connections) — `src/core/EmuFiber.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **Machine::rollFrameInInstruction_()** (8 connections) — `src/core/Machine.cpp`
- **Machine::runFrame()** (7 connections) — `src/core/Machine.cpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **.setFrameFiber()** (6 connections) — `src/core/Machine.hpp`
- **Machine::abortParked_()** (6 connections) — `src/core/Machine.cpp`
- **Machine::requestParkedAbort()** (6 connections) — `src/core/Machine.cpp`
- **.resume()** (5 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber::supported()** (5 connections) — `src/core/EmuFiber.cpp`
- **.debugBreakHit()** (5 connections) — `src/core/Machine.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **emuFiberEnter()** (5 connections) — `src/core/EmuFiber.cpp`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **EmuFiber::synchronous()** (4 connections) — `src/core/EmuFiber.cpp`
- **Machine::canLoadNow_()** (4 connections) — `src/core/Machine.cpp`
- **EM_JS()** (4 connections) — `src/core/EmuFiber.cpp`
- **.switchToFiber()** (3 connections) — `src/core/EmuFiber.hpp`
- **.switchToHost()** (3 connections) — `src/core/EmuFiber.hpp`
- **.requestParkedAbort()** (3 connections) — `src/core/Machine.hpp`
- **.abandonSlice()** (3 connections) — `src/core/Blitter.hpp`
- *... and 58 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (16 shared connections)
- [Community 18](Community_18.md) (10 shared connections)
- [Community 327](Community_327.md) (8 shared connections)
- [Community 550](Community_550.md) (6 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 37](Community_37.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 85](Community_85.md) (2 shared connections)
- [Community 48](Community_48.md) (2 shared connections)
- [Community 68](Community_68.md) (2 shared connections)
- [Community 26](Community_26.md) (2 shared connections)
- [Community 445](Community_445.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Blitter.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 135 (72%)
- INFERRED: 53 (28%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*