# Community 389

> 32 nodes

## Key Concepts

- **TtScsi** (41 connections) — `src/io/TtScsi.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **applyDrives()** (11 connections) — `src/android/main_android.cpp`
- **.unmount()** (9 connections) — `src/io/FalconIde.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.cdRomId()** (9 connections) — `src/io/Ncr5380.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **.connectScsiCdRom()** (7 connections) — `src/core/Machine.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **.unmount()** (6 connections) — `src/io/TtScsi.hpp`
- **.resetGlue()** (5 connections) — `src/core/Shifter.hpp`
- **.disconnectScsiCdRom()** (5 connections) — `src/core/Machine.hpp`
- **.reset()** (5 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.audioActive()** (2 connections) — `src/io/CdRom.hpp`
- **.dmaControlReg()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaCount()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaPointer()** (2 connections) — `src/io/TtScsi.hpp`
- **TtScsi::resetDmac()** (2 connections) — `src/io/TtScsi.cpp`
- *... and 7 more nodes in this community*

## Relationships

- [Community 136](Community_136.md) (19 shared connections)
- [Community 10](Community_10.md) (18 shared connections)
- [Community 64](Community_64.md) (8 shared connections)
- [Community 255](Community_255.md) (5 shared connections)
- [Community 8](Community_8.md) (5 shared connections)
- [Community 42](Community_42.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 327](Community_327.md) (4 shared connections)
- [Community 32](Community_32.md) (3 shared connections)
- [Community 272](Community_272.md) (3 shared connections)
- [Community 47](Community_47.md) (3 shared connections)
- [Community 53](Community_53.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/android/main_android.cpp`
- `src/core/Bus.cpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/gui/App.cpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 72 (46%)
- INFERRED: 86 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*