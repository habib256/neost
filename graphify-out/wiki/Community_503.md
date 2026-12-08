# Community 503

> 78 nodes

## Key Concepts

- **consumeMediaRequests()** (49 connections) — `src/gui/AppLoop.cpp`
- **TtScsi** (39 connections) — `src/io/TtScsi.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **.resolvePath()** (12 connections) — `src/gui/App.hpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **mountCd()** (12 connections) — `src/libretro/neost_libretro.cpp`
- **string** (12 connections)
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **applyDrives()** (11 connections) — `src/android/main_android.cpp`
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- **.unmount()** (10 connections) — `src/io/FalconIde.hpp`
- **.mountedPath()** (10 connections) — `src/io/Acsi.hpp`
- **App::falconIdeApply()** (9 connections) — `src/gui/App.cpp`
- **App::usatanApply()** (9 connections) — `src/gui/App.cpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.changeScsiCdRom()** (9 connections) — `src/core/Machine.hpp`
- **.cdRomId()** (9 connections) — `src/io/Ncr5380.hpp`
- **string** (9 connections)
- **.setByteOrder()** (8 connections) — `src/io/FalconIde.hpp`
- **.unmountAcsi()** (8 connections) — `src/io/Fdc.hpp`
- **.connectScsiCdRom()** (8 connections) — `src/core/Machine.hpp`
- **neost_insert_cd()** (8 connections) — `src/web/main_web.cpp`
- *... and 53 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (28 shared connections)
- [Community 214](Community_214.md) (22 shared connections)
- [Community 64](Community_64.md) (21 shared connections)
- [Community 87](Community_87.md) (18 shared connections)
- [Community 548](Community_548.md) (12 shared connections)
- [Community 103](Community_103.md) (11 shared connections)
- [Community 293](Community_293.md) (9 shared connections)
- [Community 125](Community_125.md) (8 shared connections)
- [Community 14](Community_14.md) (7 shared connections)
- [Community 12](Community_12.md) (7 shared connections)
- [Community 550](Community_550.md) (6 shared connections)
- [Community 94](Community_94.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/android/main_android.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppLoop.cpp`
- `src/headless/main_headless.cpp`
- `src/io/Acsi.hpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`
- `src/libretro/neost_libretro.cpp`

## Audit Trail

- EXTRACTED: 172 (44%)
- INFERRED: 218 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*