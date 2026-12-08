# Community 10

> 252 nodes

## Key Concepts

- **Machine** (322 connections) — `src/core/Machine.hpp`
- **Machine.cpp** (106 connections) — `src/core/Machine.cpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **.loadStateBody_()** (21 connections) — `src/core/Machine.hpp`
- **.loadStateWithMedia()** (21 connections) — `src/core/Machine.hpp`
- **Machine::onHbl()** (21 connections) — `src/core/Machine.cpp`
- **.appendMediaState_()** (20 connections) — `src/core/Machine.hpp`
- **.loadState()** (19 connections) — `src/core/Machine.hpp`
- **.parkedInInstruction()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **.saveStateWithMedia()** (16 connections) — `src/core/Machine.hpp`
- **size_t** (16 connections)
- **.scheduleFrameEvents()** (15 connections) — `src/core/Machine.hpp`
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **Machine::onVbl()** (13 connections) — `src/core/Machine.cpp`
- **.appendState_()** (12 connections) — `src/core/Machine.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **stateCrc32()** (11 connections) — `src/core/Machine.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- *... and 227 more nodes in this community*

## Relationships

- [Community 87](Community_87.md) (80 shared connections)
- [Community 6](Community_6.md) (35 shared connections)
- [Community 653](Community_653.md) (26 shared connections)
- [Community 27](Community_27.md) (24 shared connections)
- [Community 153](Community_153.md) (23 shared connections)
- [Community 136](Community_136.md) (22 shared connections)
- [Community 292](Community_292.md) (21 shared connections)
- [Community 627](Community_627.md) (17 shared connections)
- [Community 59](Community_59.md) (12 shared connections)
- [Community 5](Community_5.md) (12 shared connections)
- [Community 550](Community_550.md) (11 shared connections)
- [Community 296](Community_296.md) (11 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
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
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/core/StateArchive.hpp`
- `src/core/VideoGlue.cpp`
- `src/gui/App.cpp`
- `src/io/CdRom.hpp`

## Audit Trail

- EXTRACTED: 606 (60%)
- INFERRED: 403 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*