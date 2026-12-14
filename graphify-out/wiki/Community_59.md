# Community 59

> 91 nodes

## Key Concepts

- **EmuFiber** (40 connections) — `src/core/EmuFiber.hpp`
- **EmuFiber.cpp** (29 connections) — `src/core/EmuFiber.cpp`
- **.parkedInInstruction()** (19 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **impl_** (16 connections) — `src/core/EmuFiber.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (11 connections) — `docs/IMPLEMENTED.md`
- **Machine::runFrame()** (10 connections) — `src/core/Machine.cpp`
- **Machine::rollFrameInInstruction_()** (8 connections) — `src/core/Machine.cpp`
- **.beginFrame_()** (6 connections) — `src/core/Machine.hpp`
- **.rollFrameInInstruction_()** (6 connections) — `src/core/Machine.hpp`
- **.setFrameFiber()** (6 connections) — `src/core/Machine.hpp`
- **Machine::abortParked_()** (6 connections) — `src/core/Machine.cpp`
- **Machine::requestParkedAbort()** (6 connections) — `src/core/Machine.cpp`
- **.resume()** (5 connections) — `src/core/EmuFiber.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **emuFiberEnter()** (5 connections) — `src/core/EmuFiber.cpp`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Blitter** (5 connections) — `docs/IMPLEMENTED.md`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **EmuFiber::supported()** (4 connections) — `src/core/EmuFiber.cpp`
- **EmuFiber::synchronous()** (4 connections) — `src/core/EmuFiber.cpp`
- *... and 66 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (33 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 24](Community_24.md) (6 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 573](Community_573.md) (4 shared connections)
- [Community 47](Community_47.md) (4 shared connections)
- [Community 64](Community_64.md) (3 shared connections)
- [Community 247](Community_247.md) (3 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 49](Community_49.md) (3 shared connections)
- [Community 95](Community_95.md) (3 shared connections)
- [Community 728](Community_728.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Blitter.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 151 (64%)
- INFERRED: 84 (36%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*