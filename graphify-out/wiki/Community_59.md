# Community 59

> 51 nodes

## Key Concepts

- **EmuFiber** (40 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber.cpp** (29 connections) — `src/core/EmuFiber.cpp`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **.resume()** (5 connections) — `src/core/EmuFiber.hpp`
- **.rollFrameInInstruction_()** (5 connections) — `src/core/Machine.hpp`
- **emuFiberEnter()** (5 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::supported()** (4 connections) — `src/core/EmuFiber.cpp`
- **EM_JS()** (4 connections) — `src/core/EmuFiber.cpp`
- **Abort** (3 connections) — `src/core/EmuFiber.hpp`
- **.switchToFiber()** (3 connections) — `src/core/EmuFiber.hpp`
- **.switchToHost()** (3 connections) — `src/core/EmuFiber.hpp`
- **.requestParkedAbort()** (3 connections) — `src/core/Machine.hpp`
- **EmuFiber::requestAbort()** (3 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::runJobs()** (3 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::yield()** (3 connections) — `src/core/EmuFiber.cpp`
- **Blit HOG : la trame continue, l'hôte reprend la main (2026-11-11)** (3 connections) — `CHANGELOG.md`
- **Blit HOG long sur le web et Android (2026-11-12)** (3 connections) — `CHANGELOG.md`
- **.setHostCanSuspend()** (2 connections) — `src/core/EmuFiber.hpp`
- **.yield()** (2 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber::EmuFiber()** (2 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::abort()** (2 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::switchToFiber()** (2 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::switchToHost()** (2 connections) — `src/core/EmuFiber.cpp`
- **fiberEntry()** (2 connections) — `src/core/EmuFiber.cpp`
- **fiberEntryWin()** (2 connections) — `src/core/EmuFiber.cpp`
- *... and 26 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (9 shared connections)
- [Community 757](Community_757.md) (4 shared connections)
- [Community 470](Community_470.md) (2 shared connections)
- [Community 47](Community_47.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 94](Community_94.md) (2 shared connections)
- [Community 64](Community_64.md) (2 shared connections)
- [Community 405](Community_405.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 16](Community_16.md) (2 shared connections)
- [Community 193](Community_193.md) (1 shared connections)
- [Community 745](Community_745.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`

## Audit Trail

- EXTRACTED: 84 (81%)
- INFERRED: 20 (19%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*