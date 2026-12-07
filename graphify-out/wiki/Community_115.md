# Community 115

> 25 nodes

## Key Concepts

- **TtScsi** (39 connections) — `src/io/TtScsi.hpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.cdRomId()** (9 connections) — `src/io/Ncr5380.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **.unmount()** (6 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.audioActive()** (2 connections) — `src/io/CdRom.hpp`
- **.dmaControlReg()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaCount()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaPointer()** (2 connections) — `src/io/TtScsi.hpp`
- **TtScsi::resetDmac()** (2 connections) — `src/io/TtScsi.cpp`
- **2026-12-04 — Falcon030 : SCSI 5380 par le DMA ST ; TT : MC68881 au choix** (2 connections) — `CHANGELOG.md`
- **array** (1 connections)
- **string** (1 connections)
- **Ncr5380** (1 connections)
- **count_** (1 connections) — `src/io/TtScsi.hpp`
- **dmaControl_** (1 connections) — `src/io/TtScsi.hpp`
- **pointer_** (1 connections) — `src/io/TtScsi.hpp`
- **residue_** (1 connections) — `src/io/TtScsi.hpp`

## Relationships

- [Community 10](Community_10.md) (12 shared connections)
- [Community 41](Community_41.md) (9 shared connections)
- [Community 571](Community_571.md) (5 shared connections)
- [Community 548](Community_548.md) (5 shared connections)
- [Community 172](Community_172.md) (5 shared connections)
- [Community 283](Community_283.md) (5 shared connections)
- [Community 174](Community_174.md) (5 shared connections)
- [Community 57](Community_57.md) (3 shared connections)
- [Community 53](Community_53.md) (3 shared connections)
- [Community 85](Community_85.md) (3 shared connections)
- [Community 68](Community_68.md) (3 shared connections)
- [Community 292](Community_292.md) (2 shared connections)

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

- EXTRACTED: 51 (46%)
- INFERRED: 59 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*