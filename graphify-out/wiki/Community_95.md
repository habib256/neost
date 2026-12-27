# Community 95

> 93 nodes

## Key Concepts

- **VideoCounter** (38 connections) — `src/core/Shifter.hpp`
- **machineIsSte()** (32 connections) — `src/core/MachineType.hpp`
- **.geometry()** (29 connections) — `src/core/Shifter.hpp`
- **Shifter::endVideoLine()** (19 connections) — `src/core/VideoCounter.cpp`
- **.write8Impl()** (18 connections) — `src/core/Shifter.hpp`
- **.addBusWaitCycles()** (16 connections) — `src/core/Cpu68k.hpp`
- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (15 connections) — `docs/IMPLEMENTED.md`
- **lineLenAttrEnv()** (14 connections) — `src/core/ShifterInternal.hpp`
- **Shifter::writeVideoCounterByte()** (12 connections) — `src/core/VideoCounter.cpp`
- **liveFrameClock_** (10 connections) — `src/core/Shifter.hpp`
- **.recordColorWrite()** (9 connections) — `src/core/Shifter.hpp`
- **Shifter::reset()** (8 connections) — `src/core/Shifter.cpp`
- **Shifter::videoCounter()** (8 connections) — `src/core/VideoCounter.cpp`
- **.beamPos()** (7 connections) — `src/core/Shifter.hpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **.renderTtLine()** (6 connections) — `src/core/Shifter.hpp`
- **Shifter::fetchWindowFrom()** (6 connections) — `src/core/VideoGlue.cpp`
- **Shifter::recordSyncWrite()** (6 connections) — `src/core/VideoGlue.cpp`
- **Shifter::timerBFrameCycleForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **.write8()** (6 connections) — `src/core/Shifter.hpp`
- **WriteMode** (5 connections) — `src/core/Shifter.hpp`
- **.wrShifter()** (5 connections) — `src/core/Bus.hpp`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- *... and 68 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (50 shared connections)
- [Community 183](Community_183.md) (32 shared connections)
- [Community 189](Community_189.md) (29 shared connections)
- [Community 27](Community_27.md) (12 shared connections)
- [Community 13](Community_13.md) (12 shared connections)
- [Community 756](Community_756.md) (9 shared connections)
- [Community 396](Community_396.md) (7 shared connections)
- [Community 541](Community_541.md) (7 shared connections)
- [Community 412](Community_412.md) (5 shared connections)
- [Community 49](Community_49.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 71](Community_71.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/MachineType.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`
- `src/core/ShifterMixed.cpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`
- `src/core/VideoWriteLog.hpp`
- `src/io/Fdc.cpp`

## Audit Trail

- EXTRACTED: 196 (56%)
- INFERRED: 154 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*