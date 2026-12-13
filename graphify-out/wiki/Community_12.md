# Community 12

> 195 nodes

## Key Concepts

- **Fdc** (370 connections) — `src/io/Fdc.hpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **.emitSound()** (7 connections) — `src/io/Fdc.hpp`
- **.selectedFloppyInserted()** (7 connections) — `src/io/Fdc.hpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCheckUpdate()** (6 connections) — `src/io/Fdc.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.wrMsteCtl()** (5 connections) — `src/core/Bus.hpp`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.cyclesPerRev()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.indexIncrease()** (5 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosBytes()** (5 connections) — `src/io/Fdc.cpp`
- *... and 170 more nodes in this community*

## Relationships

- [Community 499](Community_499.md) (75 shared connections)
- [Community 79](Community_79.md) (73 shared connections)
- [Community 214](Community_214.md) (33 shared connections)
- [Community 195](Community_195.md) (24 shared connections)
- [Community 103](Community_103.md) (20 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 354](Community_354.md) (10 shared connections)
- [Community 594](Community_594.md) (9 shared connections)
- [Community 165](Community_165.md) (9 shared connections)
- [Community 96](Community_96.md) (6 shared connections)
- [Community 509](Community_509.md) (6 shared connections)
- [Community 548](Community_548.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 461 (75%)
- INFERRED: 155 (25%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*