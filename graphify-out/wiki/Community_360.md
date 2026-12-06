# Community 360

> 13 nodes

## Key Concepts

- **.run()** (29 connections) — `src/core/Cpu68k.hpp`
- **.parkedInInstruction()** (18 connections) — `src/core/Machine.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **Machine::abortParked_()** (6 connections) — `src/core/Machine.cpp`
- **Machine::requestParkedAbort()** (6 connections) — `src/core/Machine.cpp`
- **testPsgOddWrite()** (6 connections) — `tests/psg_odd_write_logic.cpp`
- **.step()** (5 connections) — `tests/blitter_rmw_logic.cpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.beginFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.beginRun()** (3 connections) — `src/core/Scheduler.hpp`
- **main()** (2 connections) — `tests/psg_odd_write_logic.cpp`

## Relationships

- [Community 10](Community_10.md) (14 shared connections)
- [Community 27](Community_27.md) (12 shared connections)
- [Community 142](Community_142.md) (7 shared connections)
- [Community 230](Community_230.md) (4 shared connections)
- [Community 39](Community_39.md) (4 shared connections)
- [Community 116](Community_116.md) (4 shared connections)
- [Community 32](Community_32.md) (3 shared connections)
- [Community 59](Community_59.md) (3 shared connections)
- [Community 37](Community_37.md) (2 shared connections)
- [Community 46](Community_46.md) (2 shared connections)
- [Community 667](Community_667.md) (2 shared connections)
- [Community 175](Community_175.md) (2 shared connections)

## Source Files

- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/psg_odd_write_logic.cpp`

## Audit Trail

- EXTRACTED: 34 (36%)
- INFERRED: 60 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*