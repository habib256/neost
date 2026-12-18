# Community 268

> 30 nodes

## Key Concepts

- **TtScsi** (39 connections) — `src/io/TtScsi.hpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.cdRomId()** (10 connections) — `src/io/Ncr5380.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.changeScsiCdRom()** (9 connections) — `src/core/Machine.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **.serializeIdentity()** (6 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.reset()** (4 connections) — `src/io/TtScsi.hpp`
- **Bus** (4 connections)
- **StateArchive** (2 connections) — `src/io/TtScsi.hpp`
- **.audioActive()** (2 connections) — `src/io/CdRom.hpp`
- **.dmaControlReg()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaCount()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaPointer()** (2 connections) — `src/io/TtScsi.hpp`
- **TtScsi::resetDmac()** (2 connections) — `src/io/TtScsi.cpp`
- **2026-12-04 — Falcon030 : SCSI 5380 par le DMA ST ; TT : MC68881 au choix** (2 connections) — `CHANGELOG.md`
- **array** (1 connections)
- *... and 5 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (15 shared connections)
- [Community 575](Community_575.md) (13 shared connections)
- [Community 548](Community_548.md) (7 shared connections)
- [Community 172](Community_172.md) (5 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 405](Community_405.md) (4 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 464](Community_464.md) (3 shared connections)
- [Community 76](Community_76.md) (3 shared connections)
- [Community 207](Community_207.md) (3 shared connections)
- [Community 53](Community_53.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/DebugReport.cpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 60 (45%)
- INFERRED: 74 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*