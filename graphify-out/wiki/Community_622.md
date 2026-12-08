# Community 622

> 58 nodes

## Key Concepts

- **appInit()** (80 connections) — `src/gui/AppInit.cpp`
- **App::applyConfig()** (42 connections) — `src/gui/App.cpp`
- **consumeProfileRequests()** (29 connections) — `src/gui/AppLoop.cpp`
- **string** (18 connections)
- **resolveData()** (16 connections) — `src/gui/App.cpp`
- **.resolvePath()** (12 connections) — `src/gui/App.hpp`
- **consumeMixMidiRequests()** (11 connections) — `src/gui/AppLoop.cpp`
- **consumeStorageRequests()** (11 connections) — `src/gui/AppLoop.cpp`
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- **.parseCore()** (10 connections) — `src/core/Cpu68k.hpp`
- **tosFileUnsupportedMachine()** (10 connections) — `src/gui/App.cpp`
- **consumeMachineRequests()** (10 connections) — `src/gui/AppLoop.cpp`
- **App::usatanApply()** (9 connections) — `src/gui/App.cpp`
- **romLoadable()** (9 connections) — `src/gui/App.cpp`
- **parseCommandLine()** (9 connections) — `src/gui/AppInit.cpp`
- **consumeApplyRequests()** (9 connections) — `src/gui/AppLoop.cpp`
- **.setFastFdc()** (8 connections) — `src/io/Fdc.hpp`
- **.unmountAcsi()** (8 connections) — `src/io/Fdc.hpp`
- **romUnloadableReason()** (8 connections) — `src/gui/App.cpp`
- **.replaceAcsiImage()** (7 connections) — `src/io/Fdc.hpp`
- **archiveFloppies()** (7 connections) — `src/gui/App.cpp`
- **fileExists()** (7 connections) — `src/gui/App.cpp`
- **A9 — `main.cpp` passe de 5 100 lignes à 28 (2026-08-30)** (7 connections) — `CHANGELOG.md`
- **.persistedDomains()** (6 connections) — `src/gui/App.hpp`
- **.setMtcRate()** (6 connections) — `src/audio/MidiOutHost.hpp`
- *... and 33 more nodes in this community*

## Relationships

- [Community 214](Community_214.md) (39 shared connections)
- [Community 87](Community_87.md) (37 shared connections)
- [Community 550](Community_550.md) (24 shared connections)
- [Community 1](Community_1.md) (13 shared connections)
- [Community 175](Community_175.md) (13 shared connections)
- [Community 10](Community_10.md) (13 shared connections)
- [Community 62](Community_62.md) (10 shared connections)
- [Community 94](Community_94.md) (10 shared connections)
- [Community 40](Community_40.md) (7 shared connections)
- [Community 71](Community_71.md) (6 shared connections)
- [Community 103](Community_103.md) (6 shared connections)
- [Community 373](Community_373.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/audio/Audio.hpp`
- `src/audio/MidiOutHost.hpp`
- `src/audio/MidiTimecode.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppConfig.hpp`
- `src/gui/AppInit.cpp`
- `src/gui/AppLoop.cpp`
- `src/gui/HeatMapHarness.cpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`

## Audit Trail

- EXTRACTED: 142 (39%)
- INFERRED: 225 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*