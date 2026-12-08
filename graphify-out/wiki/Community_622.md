# Community 622

> 67 nodes

## Key Concepts

- **consumeMediaRequests()** (49 connections) — `src/gui/AppLoop.cpp`
- **TtScsi** (41 connections) — `src/io/TtScsi.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **machineHasDmaScsi()** (13 connections) — `src/core/MachineType.hpp`
- **.resolvePath()** (12 connections) — `src/gui/App.hpp`
- **.mount()** (12 connections) — `src/io/TtScsi.hpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **string** (12 connections)
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **applyDrives()** (11 connections) — `src/android/main_android.cpp`
- **consumeStorageRequests()** (11 connections) — `src/gui/AppLoop.cpp`
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- **.unmount()** (10 connections) — `src/io/FalconIde.hpp`
- **App::falconIdeApply()** (9 connections) — `src/gui/App.cpp`
- **App::usatanApply()** (9 connections) — `src/gui/App.cpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.changeScsiCdRom()** (9 connections) — `src/core/Machine.hpp`
- **.cdRomId()** (9 connections) — `src/io/Ncr5380.hpp`
- **.unmountAcsi()** (8 connections) — `src/io/Fdc.hpp`
- **.connectScsiCdRom()** (8 connections) — `src/core/Machine.hpp`
- **neost_mount_hd()** (8 connections) — `src/web/main_web.cpp`
- **CdAudioRoute** (7 connections) — `src/core/Machine.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- *... and 42 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (28 shared connections)
- [Community 214](Community_214.md) (21 shared connections)
- [Community 87](Community_87.md) (20 shared connections)
- [Community 85](Community_85.md) (15 shared connections)
- [Community 548](Community_548.md) (14 shared connections)
- [Community 503](Community_503.md) (11 shared connections)
- [Community 550](Community_550.md) (9 shared connections)
- [Community 103](Community_103.md) (7 shared connections)
- [Community 172](Community_172.md) (7 shared connections)
- [Community 442](Community_442.md) (6 shared connections)
- [Community 12](Community_12.md) (6 shared connections)
- [Community 68](Community_68.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/android/main_android.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppLoop.cpp`
- `src/headless/main_headless.cpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`
- `src/web/main_web.cpp`

## Audit Trail

- EXTRACTED: 146 (41%)
- INFERRED: 206 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*