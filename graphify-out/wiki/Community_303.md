# Community 303

> 30 nodes

## Key Concepts

- **TtScsi** (41 connections) — `src/io/TtScsi.hpp`
- **.mount()** (12 connections) — `src/io/TtScsi.hpp`
- **.cdAnalogOut()** (11 connections) — `src/core/Machine.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.cdRom()** (9 connections) — `src/io/FalconIde.hpp`
- **.changeScsiCdRom()** (9 connections) — `src/core/Machine.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.isCdRom()** (7 connections) — `src/io/FalconIde.hpp`
- **Machine::wireCdRoms()** (7 connections) — `src/core/Machine.cpp`
- **.unmount()** (7 connections) — `src/io/TtScsi.hpp`
- **.falconAudioIn()** (6 connections) — `src/core/Machine.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **Machine::cdAudioPlaying()** (6 connections) — `src/core/Machine.cpp`
- **.reset()** (5 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **Bus** (4 connections)
- **.audioActive()** (2 connections) — `src/io/CdRom.hpp`
- **.dmaControlReg()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaCount()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaPointer()** (2 connections) — `src/io/TtScsi.hpp`
- **TtScsi::resetDmac()** (2 connections) — `src/io/TtScsi.cpp`
- **2026-12-04 — Falcon030 : SCSI 5380 par le DMA ST ; TT : MC68881 au choix** (2 connections) — `CHANGELOG.md`
- **array** (1 connections)
- **string** (1 connections)
- *... and 5 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (13 shared connections)
- [Community 594](Community_594.md) (10 shared connections)
- [Community 548](Community_548.md) (7 shared connections)
- [Community 91](Community_91.md) (6 shared connections)
- [Community 62](Community_62.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 42](Community_42.md) (5 shared connections)
- [Community 609](Community_609.md) (5 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 53](Community_53.md) (3 shared connections)
- [Community 64](Community_64.md) (3 shared connections)
- [Community 68](Community_68.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/io/CdRom.hpp`
- `src/io/FalconIde.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 60 (46%)
- INFERRED: 71 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*