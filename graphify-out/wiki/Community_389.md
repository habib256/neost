# Community 389

> 75 nodes

## Key Concepts

- **TtScsi** (41 connections) — `src/io/TtScsi.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **string** (14 connections)
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **machineHasDmaScsi()** (13 connections) — `src/core/MachineType.hpp`
- **SessionConfig** (12 connections) — `src/core/Machine.hpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.loadTos()** (11 connections) — `src/core/Bus.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **drawPrinterWindow()** (10 connections) — `src/gui/PrinterWindow.cpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.changeScsiCdRom()** (8 connections) — `src/core/Machine.hpp`
- **printerApply()** (8 connections) — `src/gui/PrinterWindow.cpp`
- **CdAudioRoute** (7 connections) — `src/core/Machine.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **.cdAudioRouteNamed()** (7 connections) — `src/core/Machine.hpp`
- **.connectIdeCdRom()** (7 connections) — `src/core/Machine.hpp`
- **.loadCart()** (7 connections) — `src/core/Machine.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.mountedPath()** (7 connections) — `src/io/Ncr5380.hpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- *... and 50 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (32 shared connections)
- [Community 327](Community_327.md) (20 shared connections)
- [Community 136](Community_136.md) (15 shared connections)
- [Community 548](Community_548.md) (10 shared connections)
- [Community 272](Community_272.md) (9 shared connections)
- [Community 14](Community_14.md) (8 shared connections)
- [Community 32](Community_32.md) (8 shared connections)
- [Community 557](Community_557.md) (6 shared connections)
- [Community 64](Community_64.md) (6 shared connections)
- [Community 42](Community_42.md) (6 shared connections)
- [Community 158](Community_158.md) (5 shared connections)
- [Community 47](Community_47.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Shifter.hpp`
- `src/gui/App.cpp`
- `src/gui/PrinterWindow.cpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 153 (53%)
- INFERRED: 138 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*