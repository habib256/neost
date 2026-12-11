# Community 389

> 82 nodes

## Key Concepts

- **consumeMediaRequests()** (53 connections) — `src/gui/AppLoop.cpp`
- **App::applyConfig()** (43 connections) — `src/gui/App.cpp`
- **TtScsi** (41 connections) — `src/io/TtScsi.hpp`
- **string** (18 connections)
- **machineName()** (17 connections) — `src/core/MachineType.hpp`
- **resolveData()** (16 connections) — `src/gui/App.cpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **machineHasDmaScsi()** (13 connections) — `src/core/MachineType.hpp`
- **.resolvePath()** (12 connections) — `src/gui/App.hpp`
- **consumeStorageRequests()** (12 connections) — `src/gui/AppLoop.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **applyDrives()** (11 connections) — `src/android/main_android.cpp`
- **.mountedPath()** (10 connections) — `src/io/Acsi.hpp`
- **tosFileUnsupportedMachine()** (10 connections) — `src/gui/App.cpp`
- **.unmount()** (9 connections) — `src/io/FalconIde.hpp`
- **App::falconIdeApply()** (9 connections) — `src/gui/App.cpp`
- **App::usatanApply()** (9 connections) — `src/gui/App.cpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.cdRomId()** (9 connections) — `src/io/Ncr5380.hpp`
- **romLoadable()** (9 connections) — `src/gui/App.cpp`
- **.unmountAcsi()** (8 connections) — `src/io/Fdc.hpp`
- **.changeScsiCdRom()** (8 connections) — `src/core/Machine.hpp`
- *... and 57 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (37 shared connections)
- [Community 136](Community_136.md) (36 shared connections)
- [Community 327](Community_327.md) (21 shared connections)
- [Community 397](Community_397.md) (20 shared connections)
- [Community 94](Community_94.md) (20 shared connections)
- [Community 42](Community_42.md) (18 shared connections)
- [Community 64](Community_64.md) (15 shared connections)
- [Community 548](Community_548.md) (13 shared connections)
- [Community 103](Community_103.md) (10 shared connections)
- [Community 14](Community_14.md) (9 shared connections)
- [Community 1](Community_1.md) (9 shared connections)
- [Community 12](Community_12.md) (8 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/android/main_android.cpp`
- `src/core/Bus.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppLoop.cpp`
- `src/io/Acsi.hpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 190 (41%)
- INFERRED: 273 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*