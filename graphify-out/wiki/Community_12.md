# Community 12

> 192 nodes

## Key Concepts

- **Fdc** (368 connections) — `src/io/Fdc.hpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **.selectedFloppyInserted()** (7 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.cyclesPerRev()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosBytes()** (5 connections) — `src/io/Fdc.cpp`
- **Fdc::indexInit()** (5 connections) — `src/io/Fdc.cpp`
- **.setDriveEnabled()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::updateTtDiskChange()** (5 connections) — `src/io/Fdc.cpp`
- **Ncr5380** (4 connections) — `src/io/Fdc.hpp`
- **.applyFastFdc()** (4 connections) — `src/io/Fdc.hpp`
- *... and 167 more nodes in this community*

## Relationships

- [Community 499](Community_499.md) (85 shared connections)
- [Community 18](Community_18.md) (66 shared connections)
- [Community 467](Community_467.md) (36 shared connections)
- [Community 195](Community_195.md) (22 shared connections)
- [Community 103](Community_103.md) (16 shared connections)
- [Community 594](Community_594.md) (10 shared connections)
- [Community 609](Community_609.md) (9 shared connections)
- [Community 548](Community_548.md) (8 shared connections)
- [Community 65](Community_65.md) (7 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 96](Community_96.md) (6 shared connections)
- [Community 262](Community_262.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`

## Audit Trail

- EXTRACTED: 443 (76%)
- INFERRED: 140 (24%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*