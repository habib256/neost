# Community 128

> 68 nodes

## Key Concepts

- **consumeMediaRequests()** (43 connections) — `src/gui/AppLoop.cpp`
- **TtScsi** (38 connections) — `src/io/TtScsi.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **string** (12 connections)
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **applyDrives()** (11 connections) — `src/android/main_android.cpp`
- **usatanSelfTest()** (11 connections) — `src/headless/main_headless.cpp`
- **.unmount()** (10 connections) — `src/io/FalconIde.hpp`
- **.mountedPath()** (10 connections) — `src/io/Acsi.hpp`
- **App::usatanApply()** (9 connections) — `src/gui/App.cpp`
- **string** (9 connections)
- **.unmountAcsi()** (8 connections) — `src/io/Fdc.hpp`
- **.changeScsiCdRom()** (8 connections) — `src/core/Machine.hpp`
- **CdAudioRoute** (7 connections) — `src/core/Machine.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.cdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **.replaceAcsiImage()** (7 connections) — `src/io/Fdc.hpp`
- **.connectScsiCdRom()** (7 connections) — `src/core/Machine.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.cdRomId()** (7 connections) — `src/io/Ncr5380.hpp`
- *... and 43 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (33 shared connections)
- [Community 69](Community_69.md) (22 shared connections)
- [Community 214](Community_214.md) (16 shared connections)
- [Community 85](Community_85.md) (14 shared connections)
- [Community 548](Community_548.md) (12 shared connections)
- [Community 14](Community_14.md) (10 shared connections)
- [Community 103](Community_103.md) (10 shared connections)
- [Community 102](Community_102.md) (9 shared connections)
- [Community 12](Community_12.md) (9 shared connections)
- [Community 68](Community_68.md) (7 shared connections)
- [Community 228](Community_228.md) (6 shared connections)
- [Community 174](Community_174.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/android/main_android.cpp`
- `src/core/Bus.cpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/gui/App.cpp`
- `src/gui/AppLoop.cpp`
- `src/headless/main_headless.cpp`
- `src/io/Acsi.hpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 142 (43%)
- INFERRED: 187 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*