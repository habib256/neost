# Community 10

> 328 nodes

## Key Concepts

- **Machine** (360 connections) — `src/core/Machine.hpp`
- **Machine.cpp** (110 connections) — `src/core/Machine.cpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **Machine::Machine()** (25 connections) — `src/core/Machine.cpp`
- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **.loadStateWithMedia()** (21 connections) — `src/core/Machine.hpp`
- **.appendMediaState_()** (20 connections) — `src/core/Machine.hpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.parkedInInstruction()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (17 connections) — `DEV.md`
- **.saveStateWithMedia()** (16 connections) — `src/core/Machine.hpp`
- **size_t** (16 connections)
- **.adjustMachineForTos()** (14 connections) — `src/core/Machine.hpp`
- **.runTo()** (13 connections) — `src/core/Crossbar.hpp`
- **.appendState_()** (13 connections) — `src/core/Machine.hpp`
- **.setClocks()** (13 connections) — `src/core/Machine.hpp`
- **SessionConfig** (12 connections) — `src/core/Machine.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Quartz** (11 connections) — `src/core/Pacing.hpp`
- **.resolveQuartz()** (11 connections) — `src/core/Machine.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **stateCrc32()** (11 connections) — `src/core/Machine.cpp`
- *... and 303 more nodes in this community*

## Relationships

- [Community 481](Community_481.md) (83 shared connections)
- [Community 7](Community_7.md) (46 shared connections)
- [Community 303](Community_303.md) (44 shared connections)
- [Community 6](Community_6.md) (37 shared connections)
- [Community 20](Community_20.md) (28 shared connections)
- [Community 292](Community_292.md) (26 shared connections)
- [Community 27](Community_27.md) (20 shared connections)
- [Community 14](Community_14.md) (15 shared connections)
- [Community 5](Community_5.md) (15 shared connections)
- [Community 242](Community_242.md) (13 shared connections)
- [Community 86](Community_86.md) (13 shared connections)
- [Community 79](Community_79.md) (13 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CASE_STUDIES.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/TT_BRINGUP.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Pacing.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 726 (61%)
- INFERRED: 460 (39%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*