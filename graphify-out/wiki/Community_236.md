# Community 236

> 30 nodes

## Key Concepts

- **TtScsi** (41 connections) — `src/io/TtScsi.hpp`
- **scsiView()** (12 connections) — `src/core/DebugReport.cpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.mount()** (11 connections) — `src/io/TtScsi.hpp`
- **.changeScsiCdRom()** (8 connections) — `src/core/Machine.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.Tt()** (7 connections) — `tests/tt_scsi_overlay_logic.cpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **.unmount()** (6 connections) — `src/io/TtScsi.hpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- **.reset()** (5 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.resetDmac()** (4 connections) — `src/io/TtScsi.hpp`
- **.setOverlayOrigin()** (4 connections) — `src/io/Ncr5380.hpp`
- **.setWriteOverlay()** (4 connections) — `src/io/Ncr5380.hpp`
- **Bus** (4 connections)
- **.resetTtSccDma()** (3 connections) — `src/core/Bus.hpp`
- **.dmaControlReg()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaCount()** (2 connections) — `src/io/TtScsi.hpp`
- **.dmaPointer()** (2 connections) — `src/io/TtScsi.hpp`
- **TtScsi::resetDmac()** (2 connections) — `src/io/TtScsi.cpp`
- **string** (2 connections)
- **2026-12-04 — Falcon030 : SCSI 5380 par le DMA ST ; TT : MC68881 au choix** (2 connections) — `CHANGELOG.md`
- **array** (1 connections)
- **string** (1 connections)
- *... and 5 more nodes in this community*

## Relationships

- [Community 541](Community_541.md) (13 shared connections)
- [Community 548](Community_548.md) (9 shared connections)
- [Community 10](Community_10.md) (8 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 723](Community_723.md) (4 shared connections)
- [Community 91](Community_91.md) (4 shared connections)
- [Community 172](Community_172.md) (4 shared connections)
- [Community 175](Community_175.md) (3 shared connections)
- [Community 230](Community_230.md) (3 shared connections)
- [Community 757](Community_757.md) (2 shared connections)
- [Community 70](Community_70.md) (2 shared connections)
- [Community 214](Community_214.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DebugReport.cpp`
- `src/core/Machine.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/TtScsi.cpp`
- `src/io/TtScsi.hpp`
- `tests/tt_scsi_overlay_logic.cpp`

## Audit Trail

- EXTRACTED: 59 (50%)
- INFERRED: 59 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*