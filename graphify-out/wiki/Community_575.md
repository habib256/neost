# Community 575

> 95 nodes

## Key Concepts

- **appInit()** (110 connections) — `src/gui/AppInit.cpp`
- **consumeMediaRequests()** (54 connections) — `src/gui/AppLoop.cpp`
- **App::applyConfig()** (44 connections) — `src/gui/App.cpp`
- **string** (22 connections)
- **App::midiOutApply()** (21 connections) — `src/gui/App.cpp`
- **resolveData()** (20 connections) — `src/gui/App.cpp`
- **machineName()** (19 connections) — `src/core/MachineType.hpp`
- **.setTtRamSize()** (16 connections) — `src/core/Machine.hpp`
- **.falconFastRam()** (15 connections) — `src/core/Bus.hpp`
- **.resolvePath()** (14 connections) — `src/gui/App.hpp`
- **machineHasDmaScsi()** (14 connections) — `src/core/MachineType.hpp`
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **.setColorMonitor()** (12 connections) — `src/io/Mfp.hpp`
- **consumeStorageRequests()** (12 connections) — `src/gui/AppLoop.cpp`
- **.unmount()** (11 connections) — `src/io/FalconIde.hpp`
- **.setFalconCpu()** (11 connections) — `src/core/Machine.hpp`
- **romLoadable()** (11 connections) — `src/gui/App.cpp`
- **parseCommandLine()** (11 connections) — `src/gui/AppInit.cpp`
- **consumeApplyRequests()** (11 connections) — `src/gui/AppLoop.cpp`
- **.configureWorkstation()** (10 connections) — `src/gui/App.hpp`
- **.abortParked_()** (10 connections) — `src/core/Machine.hpp`
- **.mountedPath()** (10 connections) — `src/io/FalconIde.hpp`
- **prepareWorkstation()** (10 connections) — `src/gui/AppInit.cpp`
- **.parseCore()** (9 connections) — `src/core/Cpu68k.hpp`
- **App::falconIdeApply()** (9 connections) — `src/gui/App.cpp`
- *... and 70 more nodes in this community*

## Relationships

- [Community 541](Community_541.md) (55 shared connections)
- [Community 359](Community_359.md) (50 shared connections)
- [Community 757](Community_757.md) (35 shared connections)
- [Community 268](Community_268.md) (31 shared connections)
- [Community 10](Community_10.md) (28 shared connections)
- [Community 1](Community_1.md) (20 shared connections)
- [Community 464](Community_464.md) (20 shared connections)
- [Community 64](Community_64.md) (17 shared connections)
- [Community 47](Community_47.md) (13 shared connections)
- [Community 14](Community_14.md) (10 shared connections)
- [Community 207](Community_207.md) (10 shared connections)
- [Community 103](Community_103.md) (8 shared connections)

## Source Files

- `src/Workstation.hpp`
- `src/audio/GmSynth.hpp`
- `src/audio/MidiOutHost.cpp`
- `src/audio/Mt32Synth.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppConfig.hpp`
- `src/gui/AppInit.cpp`
- `src/gui/AppLoop.cpp`
- `src/gui/HeatMapHarness.cpp`
- `src/gui/TosInstall.cpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/net/MidiRing.hpp`

## Audit Trail

- EXTRACTED: 239 (37%)
- INFERRED: 400 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*