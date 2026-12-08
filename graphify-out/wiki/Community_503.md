# Community 503

> 25 nodes

## Key Concepts

- **TtScsi** (39 connections) — `src/io/TtScsi.hpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.setBlitterLine()** (10 connections) — `src/io/Mfp.hpp`
- **.changeScsiCdRom()** (9 connections) — `src/core/Machine.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **.resetGlue()** (5 connections) — `src/core/Shifter.hpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- **.reset()** (4 connections) — `src/io/TtScsi.hpp`
- **Bus** (4 connections)
- **.resetTtSccDma()** (3 connections) — `src/core/Bus.hpp`
- **.dmaControlReg()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaCount()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaPointer()** (2 connections) — `src/io/TtScsi.hpp`
- **TtScsi::resetDmac()** (2 connections) — `src/io/TtScsi.cpp`
- **2026-12-04 — Falcon030 : SCSI 5380 par le DMA ST ; TT : MC68881 au choix** (2 connections) — `CHANGELOG.md`
- **array** (1 connections)
- **Ncr5380** (1 connections)
- **count_** (1 connections) — `src/io/TtScsi.hpp`
- **dmaControl_** (1 connections) — `src/io/TtScsi.hpp`
- **pointer_** (1 connections) — `src/io/TtScsi.hpp`
- **residue_** (1 connections) — `src/io/TtScsi.hpp`

## Relationships

- [Community 214](Community_214.md) (10 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 37](Community_37.md) (9 shared connections)
- [Community 553](Community_553.md) (8 shared connections)
- [Community 548](Community_548.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 172](Community_172.md) (4 shared connections)
- [Community 87](Community_87.md) (3 shared connections)
- [Community 52](Community_52.md) (2 shared connections)
- [Community 91](Community_91.md) (2 shared connections)
- [Community 296](Community_296.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/io/Mfp.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 53 (42%)
- INFERRED: 72 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*