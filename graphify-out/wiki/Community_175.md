# Community 175

> 104 nodes

## Key Concepts

- **consumeMediaRequests()** (53 connections) — `src/gui/AppLoop.cpp`
- **.machineType()** (50 connections) — `src/core/Machine.hpp`
- **TtScsi** (39 connections) — `src/io/TtScsi.hpp`
- **FloppyCompatibility** (28 connections) — `src/gui/MediaPages.hpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **drawOverlays()** (13 connections) — `src/gui/AppLoop.cpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **drawFloppyPage()** (12 connections) — `src/gui/MediaPages.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **applyDrives()** (11 connections) — `src/android/main_android.cpp`
- **.unmount()** (10 connections) — `src/io/FalconIde.hpp`
- **.cdRomId()** (10 connections) — `src/io/Ncr5380.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.changeScsiCdRom()** (9 connections) — `src/core/Machine.hpp`
- **drawHardDiskPage()** (9 connections) — `src/gui/MediaPages.cpp`
- **floppyProfileAffected()** (9 connections) — `src/gui/MediaPages.cpp`
- **.connectScsiCdRom()** (8 connections) — `src/core/Machine.hpp`
- **.mountedPath()** (8 connections) — `src/io/Ncr5380.hpp`
- **drawCpuState()** (8 connections) — `src/gui/DebugWindows.cpp`
- **neost_insert_cd()** (8 connections) — `src/web/main_web.cpp`
- **neost_mount_hd()** (8 connections) — `src/web/main_web.cpp`
- *... and 79 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (34 shared connections)
- [Community 136](Community_136.md) (34 shared connections)
- [Community 67](Community_67.md) (25 shared connections)
- [Community 550](Community_550.md) (20 shared connections)
- [Community 548](Community_548.md) (13 shared connections)
- [Community 64](Community_64.md) (13 shared connections)
- [Community 42](Community_42.md) (12 shared connections)
- [Community 58](Community_58.md) (9 shared connections)
- [Community 70](Community_70.md) (9 shared connections)
- [Community 6](Community_6.md) (8 shared connections)
- [Community 723](Community_723.md) (7 shared connections)
- [Community 68](Community_68.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/android/main_android.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/YM2149.hpp`
- `src/gui/App.cpp`
- `src/gui/AppLoop.cpp`
- `src/gui/DebugWindows.cpp`
- `src/gui/MediaPages.cpp`
- `src/gui/MediaPages.hpp`
- `src/gui/UiCommon.cpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Mfp.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`

## Audit Trail

- EXTRACTED: 200 (44%)
- INFERRED: 257 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*