# Community 447

> 77 nodes

## Key Concepts

- **appInit()** (80 connections) — `src/gui/AppInit.cpp`
- **drawConfigWindow()** (43 connections) — `src/gui/ConfigWindow.cpp`
- **App::applyConfig()** (42 connections) — `src/gui/App.cpp`
- **consumeProfileRequests()** (29 connections) — `src/gui/AppLoop.cpp`
- **string** (18 connections)
- **machineName()** (16 connections) — `src/core/MachineType.hpp`
- **parseRamBytes()** (16 connections) — `src/core/MachineType.hpp`
- **resolveData()** (16 connections) — `src/gui/App.cpp`
- **.adjustMachineForTos()** (15 connections) — `src/core/Machine.hpp`
- **machineRamBytes()** (14 connections) — `src/core/MachineType.hpp`
- **main()** (14 connections) — `src/web/main_web.cpp`
- **.resolvePath()** (12 connections) — `src/gui/App.hpp`
- **.falconNvram()** (12 connections) — `src/core/Bus.hpp`
- **ramLabel()** (11 connections) — `src/core/MachineType.hpp`
- **consumeMixMidiRequests()** (11 connections) — `src/gui/AppLoop.cpp`
- **CpuCore** (10 connections) — `src/core/Cpu68k.hpp`
- **.parseCore()** (10 connections) — `src/core/Cpu68k.hpp`
- **App::falconIdeApply()** (9 connections) — `src/gui/App.cpp`
- **loadRtcFromConfig()** (9 connections) — `src/gui/App.cpp`
- **romLoadable()** (9 connections) — `src/gui/App.cpp`
- **parseCommandLine()** (9 connections) — `src/gui/AppInit.cpp`
- **.setEnabled()** (8 connections) — `src/core/Rewind.hpp`
- **.setFastFdc()** (8 connections) — `src/io/Fdc.hpp`
- **parseFalconCpu()** (8 connections) — `src/core/MachineType.hpp`
- **romUnloadableReason()** (8 connections) — `src/gui/App.cpp`
- *... and 52 more nodes in this community*

## Relationships

- [Community 136](Community_136.md) (48 shared connections)
- [Community 550](Community_550.md) (35 shared connections)
- [Community 10](Community_10.md) (30 shared connections)
- [Community 18](Community_18.md) (23 shared connections)
- [Community 184](Community_184.md) (21 shared connections)
- [Community 58](Community_58.md) (15 shared connections)
- [Community 94](Community_94.md) (14 shared connections)
- [Community 61](Community_61.md) (14 shared connections)
- [Community 373](Community_373.md) (13 shared connections)
- [Community 62](Community_62.md) (12 shared connections)
- [Community 27](Community_27.md) (10 shared connections)
- [Community 93](Community_93.md) (10 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/audio/Audio.hpp`
- `src/audio/DriveSound.hpp`
- `src/audio/MidiOutHost.cpp`
- `src/audio/MidiOutHost.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Rewind.hpp`
- `src/core/YM2149.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppConfig.hpp`
- `src/gui/AppInit.cpp`
- `src/gui/AppLoop.cpp`
- `src/gui/ConfigWindow.cpp`
- `src/gui/HeatMapHarness.cpp`

## Audit Trail

- EXTRACTED: 214 (42%)
- INFERRED: 294 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*