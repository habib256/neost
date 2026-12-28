# Community 10

> 304 nodes

## Key Concepts

- **Machine** (385 connections) — `src/core/Machine.hpp`
- **Machine.cpp** (126 connections) — `src/core/Machine.cpp`
- **testTosImageLoad()** (63 connections) — `tests/selftest_logic.cpp`
- **Machine::installSchedulerCallbacks()** (44 connections) — `src/core/Machine.cpp`
- **.saveState()** (25 connections) — `src/core/Machine.hpp`
- **.loadState()** (24 connections) — `src/core/Machine.hpp`
- **.loadStateBody_()** (24 connections) — `src/core/Machine.hpp`
- **.stateMatchesSession_()** (24 connections) — `src/core/Machine.hpp`
- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **.loadStateWithMedia()** (22 connections) — `src/core/Machine.hpp`
- **.appendMediaState_()** (20 connections) — `src/core/Machine.hpp`
- **.scheduleFrameEvents()** (19 connections) — `src/core/Machine.hpp`
- **.wakestate()** (19 connections) — `src/core/Shifter.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **size_t** (18 connections)
- **.diskRollback()** (16 connections) — `src/core/Machine.hpp`
- **.saveStateWithMedia()** (16 connections) — `src/core/Machine.hpp`
- **.setTtRamSize()** (16 connections) — `src/core/Machine.hpp`
- **.adjustMachineForTos()** (14 connections) — `src/core/Machine.hpp`
- **loadAdoptingWakeState()** (14 connections) — `src/gui/AppLoop.cpp`
- **.runTo()** (13 connections) — `src/core/Crossbar.hpp`
- **.appendState_()** (13 connections) — `src/core/Machine.hpp`
- **.setClocks()** (13 connections) — `src/core/Machine.hpp`
- **.loadTos()** (13 connections) — `src/core/Bus.hpp`
- *... and 279 more nodes in this community*

## Relationships

- [Community 418](Community_418.md) (66 shared connections)
- [Community 6](Community_6.md) (56 shared connections)
- [Community 49](Community_49.md) (44 shared connections)
- [Community 292](Community_292.md) (39 shared connections)
- [Community 787](Community_787.md) (31 shared connections)
- [Community 71](Community_71.md) (24 shared connections)
- [Community 242](Community_242.md) (23 shared connections)
- [Community 27](Community_27.md) (22 shared connections)
- [Community 5](Community_5.md) (19 shared connections)
- [Community 541](Community_541.md) (18 shared connections)
- [Community 76](Community_76.md) (17 shared connections)
- [Community 228](Community_228.md) (16 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `docs/PERFORMANCE.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Crossbar.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Shifter.hpp`
- `src/core/StateArchive.hpp`
- `src/gui/AppLoop.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`

## Audit Trail

- EXTRACTED: 736 (53%)
- INFERRED: 649 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*