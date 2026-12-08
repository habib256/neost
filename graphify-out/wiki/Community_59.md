# Community 59

> 81 nodes

## Key Concepts

- **EmuFiber** (40 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber.cpp** (29 connections) — `src/core/EmuFiber.cpp`
- **.parkedInInstruction()** (18 connections) — `src/core/Machine.hpp`
- **impl_** (16 connections) — `src/core/EmuFiber.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **Machine::runFrame()** (7 connections) — `src/core/Machine.cpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **.setFrameFiber()** (6 connections) — `src/core/Machine.hpp`
- **Machine::abortParked_()** (6 connections) — `src/core/Machine.cpp`
- **Machine::requestParkedAbort()** (6 connections) — `src/core/Machine.cpp`
- **.resume()** (5 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber::supported()** (5 connections) — `src/core/EmuFiber.cpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **emuFiberEnter()** (5 connections) — `src/core/EmuFiber.cpp`
- **windows** (5 connections)
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **EmuFiber::synchronous()** (4 connections) — `src/core/EmuFiber.cpp`
- **Machine::canLoadNow_()** (4 connections) — `src/core/Machine.cpp`
- **EM_JS()** (4 connections) — `src/core/EmuFiber.cpp`
- **Abort** (3 connections) — `src/core/EmuFiber.hpp`
- **.switchToFiber()** (3 connections) — `src/core/EmuFiber.hpp`
- **.switchToHost()** (3 connections) — `src/core/EmuFiber.hpp`
- **.abandonSlice()** (3 connections) — `src/core/Blitter.hpp`
- **EmuFiber::requestAbort()** (3 connections) — `src/core/EmuFiber.cpp`
- *... and 56 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (20 shared connections)
- [Community 447](Community_447.md) (6 shared connections)
- [Community 653](Community_653.md) (6 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 550](Community_550.md) (3 shared connections)
- [Community 701](Community_701.md) (2 shared connections)
- [Community 102](Community_102.md) (2 shared connections)
- [Community 37](Community_37.md) (2 shared connections)
- [Community 64](Community_64.md) (2 shared connections)
- [Community 58](Community_58.md) (2 shared connections)
- [Community 45](Community_45.md) (2 shared connections)
- [Community 399](Community_399.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `extern/lzma/7zWindows.h`
- `src/core/Blitter.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`

## Audit Trail

- EXTRACTED: 136 (74%)
- INFERRED: 47 (26%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*