# Community 172

> 30 nodes

## Key Concepts

- **TtScsi** (39 connections) — `src/io/TtScsi.hpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **.setBlitterLine()** (10 connections) — `src/io/Mfp.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.Tt()** (7 connections) — `tests/tt_scsi_overlay_logic.cpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **.unmount()** (6 connections) — `src/io/TtScsi.hpp`
- **.resetGlue()** (5 connections) — `src/core/Shifter.hpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.setWriteOverlay()** (4 connections) — `src/io/Ncr5380.hpp`
- **.reset()** (4 connections) — `src/io/TtScsi.hpp`
- **Bus** (4 connections)
- **.resetTtSccDma()** (3 connections) — `src/core/Bus.hpp`
- **.dmaControlReg()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaCount()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaPointer()** (2 connections) — `src/io/TtScsi.hpp`
- **TtScsi::resetDmac()** (2 connections) — `src/io/TtScsi.cpp`
- **2026-12-04 — Falcon030 : SCSI 5380 par le DMA ST ; TT : MC68881 au choix** (2 connections) — `CHANGELOG.md`
- **array** (1 connections)
- **string** (1 connections)
- *... and 5 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (11 shared connections)
- [Community 37](Community_37.md) (9 shared connections)
- [Community 14](Community_14.md) (8 shared connections)
- [Community 548](Community_548.md) (8 shared connections)
- [Community 359](Community_359.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 18](Community_18.md) (4 shared connections)
- [Community 185](Community_185.md) (4 shared connections)
- [Community 214](Community_214.md) (4 shared connections)
- [Community 174](Community_174.md) (4 shared connections)
- [Community 212](Community_212.md) (3 shared connections)
- [Community 292](Community_292.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Shifter.hpp`
- `src/io/Mfp.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`
- `tests/tt_scsi_overlay_logic.cpp`

## Audit Trail

- EXTRACTED: 59 (42%)
- INFERRED: 82 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*