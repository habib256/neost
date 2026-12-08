# Community 59

> 79 nodes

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
- **EmuFiber::runJobs()** (3 connections) — `src/core/EmuFiber.cpp`
- *... and 54 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (14 shared connections)
- [Community 292](Community_292.md) (13 shared connections)
- [Community 627](Community_627.md) (6 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 415](Community_415.md) (3 shared connections)
- [Community 87](Community_87.md) (3 shared connections)
- [Community 557](Community_557.md) (3 shared connections)
- [Community 442](Community_442.md) (2 shared connections)
- [Community 37](Community_37.md) (2 shared connections)
- [Community 79](Community_79.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 170](Community_170.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Blitter.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 133 (74%)
- INFERRED: 47 (26%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*