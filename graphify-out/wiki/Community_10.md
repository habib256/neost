# Community 10

> 246 nodes

## Key Concepts

- **Machine** (322 connections) — `src/core/Machine.hpp`
- **Machine.cpp** (106 connections) — `src/core/Machine.cpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.restartLostSession_()** (36 connections) — `src/core/Machine.hpp`
- **.stateMatchesSession_()** (24 connections) — `src/core/Machine.hpp`
- **.loadStateBody_()** (21 connections) — `src/core/Machine.hpp`
- **.loadStateWithMedia()** (21 connections) — `src/core/Machine.hpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **.parkedInInstruction()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **.saveStateWithMedia()** (16 connections) — `src/core/Machine.hpp`
- **size_t** (16 connections)
- **.ttRtc()** (15 connections) — `src/core/Bus.hpp`
- **SessionConfig** (12 connections) — `src/core/Machine.hpp`
- **.falconNvram()** (12 connections) — `src/core/Bus.hpp`
- **.runTo()** (11 connections) — `src/core/Crossbar.hpp`
- **.setClocks()** (11 connections) — `src/core/Machine.hpp`
- **.setFalconCpu()** (11 connections) — `src/core/Machine.hpp`
- **.switchTos()** (11 connections) — `src/core/Machine.hpp`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **stateCrc32()** (11 connections) — `src/core/Machine.cpp`
- **Clavier, souris, joystick (ACIA 6850 / IKBD HD6301)** (11 connections) — `docs/IMPLEMENTED.md`
- **.abortParked_()** (10 connections) — `src/core/Machine.hpp`
- **.sessionConfig()** (10 connections) — `src/core/Machine.hpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- *... and 221 more nodes in this community*

## Relationships

- [Community 292](Community_292.md) (54 shared connections)
- [Community 13](Community_13.md) (51 shared connections)
- [Community 87](Community_87.md) (44 shared connections)
- [Community 653](Community_653.md) (38 shared connections)
- [Community 6](Community_6.md) (29 shared connections)
- [Community 627](Community_627.md) (23 shared connections)
- [Community 296](Community_296.md) (20 shared connections)
- [Community 40](Community_40.md) (17 shared connections)
- [Community 172](Community_172.md) (16 shared connections)
- [Community 175](Community_175.md) (16 shared connections)
- [Community 622](Community_622.md) (13 shared connections)
- [Community 503](Community_503.md) (12 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/LIBRETRO.md`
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
- `src/gui/App.cpp`
- `src/io/Dsp56001.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 587 (57%)
- INFERRED: 443 (43%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*