# Community 415

> 138 nodes

## Key Concepts

- **appInit()** (100 connections) — `src/gui/AppInit.cpp`
- **MachineType** (82 connections) — `src/core/MachineType.hpp`
- **.reconfigure()** (54 connections) — `src/core/Machine.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **App::applyConfig()** (43 connections) — `src/gui/App.cpp`
- **.restartLostSession_()** (36 connections) — `src/core/Machine.hpp`
- **machineIsSte()** (32 connections) — `src/core/MachineType.hpp`
- **Machine::Machine()** (25 connections) — `src/core/Machine.cpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **machineName()** (17 connections) — `src/core/MachineType.hpp`
- **FalconCpu** (16 connections) — `src/core/MachineType.hpp`
- **switchRom()** (16 connections) — `src/android/main_android.cpp`
- **.ttRtc()** (15 connections) — `src/core/Bus.hpp`
- **machineRamBytes()** (15 connections) — `src/core/MachineType.hpp`
- **.falconNvram()** (14 connections) — `src/core/Bus.hpp`
- **machineHasDmaScsi()** (14 connections) — `src/core/MachineType.hpp`
- **machineHasDmaSound()** (14 connections) — `src/core/MachineType.hpp`
- **.setClocks()** (13 connections) — `src/core/Machine.hpp`
- **SessionConfig** (12 connections) — `src/core/Machine.hpp`
- **.loadTos()** (12 connections) — `src/core/Bus.hpp`
- **CpuCore** (11 connections) — `src/core/Cpu68k.hpp`
- **Quartz** (11 connections) — `src/core/Pacing.hpp`
- **.resolveQuartz()** (11 connections) — `src/core/Machine.hpp`
- **.setFalconCpu()** (11 connections) — `src/core/Machine.hpp`
- **machineHasBlitter()** (11 connections) — `src/core/MachineType.hpp`
- *... and 113 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (77 shared connections)
- [Community 14](Community_14.md) (55 shared connections)
- [Community 54](Community_54.md) (35 shared connections)
- [Community 9](Community_9.md) (28 shared connections)
- [Community 27](Community_27.md) (27 shared connections)
- [Community 48](Community_48.md) (23 shared connections)
- [Community 6](Community_6.md) (22 shared connections)
- [Community 127](Community_127.md) (18 shared connections)
- [Community 761](Community_761.md) (14 shared connections)
- [Community 751](Community_751.md) (13 shared connections)
- [Community 117](Community_117.md) (11 shared connections)
- [Community 79](Community_79.md) (11 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `extern/moira/Moira/Moira.h`
- `src/android/AndroidRoms.hpp`
- `src/android/main_android.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Pacing.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/core/VideoGlue.hpp`

## Audit Trail

- EXTRACTED: 346 (41%)
- INFERRED: 495 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*