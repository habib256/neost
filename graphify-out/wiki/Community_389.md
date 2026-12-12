# Community 389

> 67 nodes

## Key Concepts

- **TtScsi** (41 connections) — `src/io/TtScsi.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **string** (14 connections)
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **SessionConfig** (12 connections) — `src/core/Machine.hpp`
- **.mount()** (12 connections) — `src/io/TtScsi.hpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **drawPrinterWindow()** (10 connections) — `src/gui/PrinterWindow.cpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.changeScsiCdRom()** (9 connections) — `src/core/Machine.hpp`
- **.connectScsiCdRom()** (8 connections) — `src/core/Machine.hpp`
- **printerApply()** (8 connections) — `src/gui/PrinterWindow.cpp`
- **CdAudioRoute** (7 connections) — `src/core/Machine.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **.cdAudioRouteNamed()** (7 connections) — `src/core/Machine.hpp`
- **.connectIdeCdRom()** (7 connections) — `src/core/Machine.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.unmount()** (7 connections) — `src/io/TtScsi.hpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **.loadDisk()** (6 connections) — `src/core/Machine.hpp`
- *... and 42 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (31 shared connections)
- [Community 136](Community_136.md) (14 shared connections)
- [Community 272](Community_272.md) (10 shared connections)
- [Community 94](Community_94.md) (9 shared connections)
- [Community 548](Community_548.md) (8 shared connections)
- [Community 158](Community_158.md) (7 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 557](Community_557.md) (6 shared connections)
- [Community 47](Community_47.md) (6 shared connections)
- [Community 64](Community_64.md) (6 shared connections)
- [Community 42](Community_42.md) (5 shared connections)
- [Community 32](Community_32.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/gui/App.cpp`
- `src/gui/PrinterWindow.cpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 136 (53%)
- INFERRED: 121 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*