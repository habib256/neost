# Community 65

> 75 nodes

## Key Concepts

- **EmuFiber** (40 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber.cpp** (29 connections) — `src/core/EmuFiber.cpp`
- **.parkedInInstruction()** (22 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **impl_** (16 connections) — `src/core/EmuFiber.hpp`
- **.rollFrameInInstruction_()** (6 connections) — `src/core/Machine.hpp`
- **.setFrameFiber()** (6 connections) — `src/core/Machine.hpp`
- **Machine::requestParkedAbort()** (6 connections) — `src/core/Machine.cpp`
- **.resume()** (5 connections) — `src/core/EmuFiber.hpp`
- **.firstEdgeSubAtOrAfter()** (5 connections) — `src/io/Mfp.hpp`
- **emuFiberEnter()** (5 connections) — `src/core/EmuFiber.cpp`
- **Blitter** (5 connections) — `docs/IMPLEMENTED.md`
- **EmuFiber::supported()** (4 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::synchronous()** (4 connections) — `src/core/EmuFiber.cpp`
- **Machine::canLoadNow_()** (4 connections) — `src/core/Machine.cpp`
- **EM_JS()** (4 connections) — `src/core/EmuFiber.cpp`
- **.switchToFiber()** (3 connections) — `src/core/EmuFiber.hpp`
- **.switchToHost()** (3 connections) — `src/core/EmuFiber.hpp`
- **.requestParkedAbort()** (3 connections) — `src/core/Machine.hpp`
- **EmuFiber::requestAbort()** (3 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::runJobs()** (3 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::yield()** (3 connections) — `src/core/EmuFiber.cpp`
- **Blit HOG long sur le web et Android (2026-11-12)** (3 connections) — `CHANGELOG.md`
- **.setHostCanSuspend()** (2 connections) — `src/core/EmuFiber.hpp`
- **.yield()** (2 connections) — `src/core/EmuFiber.hpp`
- *... and 50 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (16 shared connections)
- [Community 154](Community_154.md) (6 shared connections)
- [Community 757](Community_757.md) (5 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 26](Community_26.md) (3 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 36](Community_36.md) (3 shared connections)
- [Community 350](Community_350.md) (3 shared connections)
- [Community 64](Community_64.md) (2 shared connections)
- [Community 207](Community_207.md) (2 shared connections)
- [Community 9](Community_9.md) (2 shared connections)
- [Community 853](Community_853.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/IMPLEMENTED.md`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 115 (67%)
- INFERRED: 56 (33%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*