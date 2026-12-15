# Community 59

> 55 nodes

## Key Concepts

- **EmuFiber** (40 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber.cpp** (29 connections) — `src/core/EmuFiber.cpp`
- **.parkedInInstruction()** (19 connections) — `src/core/Machine.hpp`
- **Machine::runFrame()** (10 connections) — `src/core/Machine.cpp`
- **.setFrameFiber()** (6 connections) — `src/core/Machine.hpp`
- **Machine::abortParked_()** (6 connections) — `src/core/Machine.cpp`
- **Machine::requestParkedAbort()** (6 connections) — `src/core/Machine.cpp`
- **.resume()** (5 connections) — `src/core/EmuFiber.hpp`
- **emuFiberEnter()** (5 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::supported()** (4 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::synchronous()** (4 connections) — `src/core/EmuFiber.cpp`
- **Machine::canLoadNow_()** (4 connections) — `src/core/Machine.cpp`
- **EM_JS()** (4 connections) — `src/core/EmuFiber.cpp`
- **.switchToFiber()** (3 connections) — `src/core/EmuFiber.hpp`
- **.switchToHost()** (3 connections) — `src/core/EmuFiber.hpp`
- **.abandonSlice()** (3 connections) — `src/core/Blitter.hpp`
- **EmuFiber::requestAbort()** (3 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::runJobs()** (3 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::yield()** (3 connections) — `src/core/EmuFiber.cpp`
- **.setHostCanSuspend()** (2 connections) — `src/core/EmuFiber.hpp`
- **.runFrameBody_()** (2 connections) — `src/core/Machine.hpp`
- **EmuFiber::EmuFiber()** (2 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::abort()** (2 connections) — `src/core/EmuFiber.cpp`
- **.parked()** (2 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber::switchToFiber()** (2 connections) — `src/core/EmuFiber.cpp`
- *... and 30 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (8 shared connections)
- [Community 32](Community_32.md) (6 shared connections)
- [Community 370](Community_370.md) (3 shared connections)
- [Community 230](Community_230.md) (3 shared connections)
- [Community 47](Community_47.md) (3 shared connections)
- [Community 621](Community_621.md) (3 shared connections)
- [Community 428](Community_428.md) (2 shared connections)
- [Community 41](Community_41.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 212](Community_212.md) (2 shared connections)
- [Community 64](Community_64.md) (2 shared connections)
- [Community 757](Community_757.md) (2 shared connections)

## Source Files

- `src/core/Blitter.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`

## Audit Trail

- EXTRACTED: 101 (77%)
- INFERRED: 30 (23%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*