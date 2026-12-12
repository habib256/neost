# Community 59

> 78 nodes

## Key Concepts

- **EmuFiber** (40 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber.cpp** (29 connections) — `src/core/EmuFiber.cpp`
- **.parkedInInstruction()** (18 connections) — `src/core/Machine.hpp`
- **impl_** (16 connections) — `src/core/EmuFiber.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **Machine::rollFrameInInstruction_()** (8 connections) — `src/core/Machine.cpp`
- **Machine::runFrame()** (7 connections) — `src/core/Machine.cpp`
- **.setFrameFiber()** (6 connections) — `src/core/Machine.hpp`
- **Machine::abortParked_()** (6 connections) — `src/core/Machine.cpp`
- **Machine::requestParkedAbort()** (6 connections) — `src/core/Machine.cpp`
- **.resume()** (5 connections) — `src/core/EmuFiber.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **emuFiberEnter()** (5 connections) — `src/core/EmuFiber.cpp`
- **.beginFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **EmuFiber::supported()** (4 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::synchronous()** (4 connections) — `src/core/EmuFiber.cpp`
- **Machine::canLoadNow_()** (4 connections) — `src/core/Machine.cpp`
- **EM_JS()** (4 connections) — `src/core/EmuFiber.cpp`
- **.switchToFiber()** (3 connections) — `src/core/EmuFiber.hpp`
- **.switchToHost()** (3 connections) — `src/core/EmuFiber.hpp`
- **.abandonSlice()** (3 connections) — `src/core/Blitter.hpp`
- **EmuFiber::requestAbort()** (3 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::runJobs()** (3 connections) — `src/core/EmuFiber.cpp`
- *... and 53 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (24 shared connections)
- [Community 20](Community_20.md) (6 shared connections)
- [Community 191](Community_191.md) (3 shared connections)
- [Community 47](Community_47.md) (3 shared connections)
- [Community 481](Community_481.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 91](Community_91.md) (2 shared connections)
- [Community 64](Community_64.md) (2 shared connections)
- [Community 292](Community_292.md) (2 shared connections)
- [Community 86](Community_86.md) (2 shared connections)
- [Community 214](Community_214.md) (2 shared connections)
- [Community 573](Community_573.md) (2 shared connections)

## Source Files

- `src/core/Blitter.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 130 (75%)
- INFERRED: 44 (25%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*