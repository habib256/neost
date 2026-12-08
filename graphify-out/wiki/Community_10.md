# Community 10

> 241 nodes

## Key Concepts

- **Machine** (322 connections) — `src/core/Machine.hpp`
- **Machine.cpp** (106 connections) — `src/core/Machine.cpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.restartLostSession_()** (36 connections) — `src/core/Machine.hpp`
- **.stateMatchesSession_()** (24 connections) — `src/core/Machine.hpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **.loadStateBody_()** (21 connections) — `src/core/Machine.hpp`
- **.loadStateWithMedia()** (21 connections) — `src/core/Machine.hpp`
- **Machine::onHbl()** (21 connections) — `src/core/Machine.cpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.parkedInInstruction()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **size_t** (16 connections)
- **.ttRtc()** (15 connections) — `src/core/Bus.hpp`
- **SessionConfig** (12 connections) — `src/core/Machine.hpp`
- **.falconNvram()** (12 connections) — `src/core/Bus.hpp`
- **.runTo()** (11 connections) — `src/core/Crossbar.hpp`
- **.setClocks()** (11 connections) — `src/core/Machine.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **stateCrc32()** (11 connections) — `src/core/Machine.cpp`
- **.sessionConfig()** (10 connections) — `src/core/Machine.hpp`
- **.stateHeaderOk()** (9 connections) — `src/core/Machine.hpp`
- **.stateWithMediaConfig()** (9 connections) — `src/core/Machine.hpp`
- **Machine::syncDsp()** (9 connections) — `src/core/Machine.cpp`
- **loadRtcFromConfig()** (9 connections) — `src/gui/App.cpp`
- *... and 216 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (65 shared connections)
- [Community 87](Community_87.md) (45 shared connections)
- [Community 653](Community_653.md) (45 shared connections)
- [Community 292](Community_292.md) (44 shared connections)
- [Community 503](Community_503.md) (28 shared connections)
- [Community 627](Community_627.md) (24 shared connections)
- [Community 5](Community_5.md) (18 shared connections)
- [Community 27](Community_27.md) (16 shared connections)
- [Community 40](Community_40.md) (15 shared connections)
- [Community 632](Community_632.md) (14 shared connections)
- [Community 214](Community_214.md) (12 shared connections)
- [Community 133](Community_133.md) (12 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CPU_SWAP_GATE.md`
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
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/core/StateArchive.hpp`
- `src/core/VideoGlue.cpp`
- `src/core/YM2149.hpp`
- `src/gui/App.cpp`
- `src/headless/TtLan.cpp`

## Audit Trail

- EXTRACTED: 590 (59%)
- INFERRED: 415 (41%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*