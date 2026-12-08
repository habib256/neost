# Community 503

> 57 nodes

## Key Concepts

- **consumeMediaRequests()** (49 connections) — `src/gui/AppLoop.cpp`
- **TtScsi** (39 connections) — `src/io/TtScsi.hpp`
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **machineHasDmaScsi()** (13 connections) — `src/core/MachineType.hpp`
- **SessionConfig** (12 connections) — `src/core/Machine.hpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **string** (12 connections)
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **applyDrives()** (11 connections) — `src/android/main_android.cpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.changeScsiCdRom()** (9 connections) — `src/core/Machine.hpp`
- **.cdRomId()** (9 connections) — `src/io/Ncr5380.hpp`
- **.connectScsiCdRom()** (8 connections) — `src/core/Machine.hpp`
- **CdAudioRoute** (7 connections) — `src/core/Machine.hpp`
- **.mountedCartPath()** (7 connections) — `src/core/Bus.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **.cdAudioRouteNamed()** (7 connections) — `src/core/Machine.hpp`
- **.connectIdeCdRom()** (7 connections) — `src/core/Machine.hpp`
- **.loadCart()** (7 connections) — `src/core/Machine.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **.loadDisk()** (6 connections) — `src/core/Machine.hpp`
- **.unmount()** (6 connections) — `src/io/TtScsi.hpp`
- *... and 32 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (29 shared connections)
- [Community 214](Community_214.md) (27 shared connections)
- [Community 64](Community_64.md) (12 shared connections)
- [Community 548](Community_548.md) (8 shared connections)
- [Community 71](Community_71.md) (8 shared connections)
- [Community 87](Community_87.md) (8 shared connections)
- [Community 224](Community_224.md) (7 shared connections)
- [Community 649](Community_649.md) (6 shared connections)
- [Community 172](Community_172.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 91](Community_91.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FALCON_BRINGUP.md`
- `src/android/main_android.cpp`
- `src/core/Bus.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/gui/App.cpp`
- `src/gui/AppLoop.cpp`
- `src/io/FalconIde.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 112 (43%)
- INFERRED: 147 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*