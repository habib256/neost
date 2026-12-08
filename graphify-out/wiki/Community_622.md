# Community 622

> 38 nodes

## Key Concepts

- **TtScsi** (39 connections) — `src/io/TtScsi.hpp`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.cdRomId()** (9 connections) — `src/io/Ncr5380.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **.unmount()** (6 connections) — `src/io/TtScsi.hpp`
- **.dspCycleAt()** (5 connections) — `src/core/Machine.hpp`
- **.resetGlue()** (5 connections) — `src/core/Shifter.hpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.setSndintLevel()** (4 connections) — `src/io/Mfp.hpp`
- **.reset()** (4 connections) — `src/io/TtScsi.hpp`
- **Bus** (4 connections)
- **.resetTtSccDma()** (3 connections) — `src/core/Bus.hpp`
- **.adcSamplesPsg()** (3 connections) — `src/core/Crossbar.hpp`
- **.audioActive()** (2 connections) — `src/io/CdRom.hpp`
- *... and 13 more nodes in this community*

## Relationships

- [Community 174](Community_174.md) (10 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 293](Community_293.md) (8 shared connections)
- [Community 496](Community_496.md) (8 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 548](Community_548.md) (6 shared connections)
- [Community 175](Community_175.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 133](Community_133.md) (5 shared connections)
- [Community 87](Community_87.md) (5 shared connections)
- [Community 172](Community_172.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FALCON_BRINGUP.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Crossbar.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Mfp.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 79 (44%)
- INFERRED: 99 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*