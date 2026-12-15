# Community 627

> 36 nodes

## Key Concepts

- **TtScsi** (41 connections) — `src/io/TtScsi.hpp`
- **Bus::peripheralReset()** (15 connections) — `src/core/Bus.cpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.cdRomId()** (9 connections) — `src/io/Ncr5380.hpp`
- **.changeScsiCdRom()** (8 connections) — `src/core/Machine.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.resetNova()** (7 connections) — `src/core/Bus.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **.unmount()** (6 connections) — `src/io/TtScsi.hpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- **.reset()** (5 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **Bus** (4 connections)
- **.resetTtSccDma()** (3 connections) — `src/core/Bus.hpp`
- **.audioActive()** (2 connections) — `src/io/CdRom.hpp`
- **.dmaControlReg()** (2 connections) — `src/io/TtScsi.hpp`
- *... and 11 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (14 shared connections)
- [Community 54](Community_54.md) (14 shared connections)
- [Community 545](Community_545.md) (10 shared connections)
- [Community 548](Community_548.md) (7 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 757](Community_757.md) (6 shared connections)
- [Community 296](Community_296.md) (6 shared connections)
- [Community 172](Community_172.md) (5 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 9](Community_9.md) (3 shared connections)
- [Community 53](Community_53.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 74 (45%)
- INFERRED: 91 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*