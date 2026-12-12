# Community 12

> 165 nodes

## Key Concepts

- **Fdc** (370 connections) — `src/io/Fdc.hpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **Fdc::refreshDriveSide()** (7 connections) — `src/io/Fdc.cpp`
- **.selectedFloppyInserted()** (7 connections) — `src/io/Fdc.hpp`
- **.indexInit()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateTtDiskChange()** (5 connections) — `src/io/Fdc.hpp`
- **.setDriveEnabled()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::updateTtDiskChange()** (5 connections) — `src/io/Fdc.cpp`
- **Ncr5380** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (4 connections) — `src/io/Fdc.hpp`
- **.selectedDrive()** (4 connections) — `src/io/Fdc.hpp`
- **function** (4 connections)
- **.acsiDmaTransfer()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.updateReadAddress()** (3 connections) — `src/io/Fdc.hpp`
- **.writeTrackBuffer()** (3 connections) — `src/io/Fdc.hpp`
- **.onVbl()** (3 connections) — `src/core/Machine.hpp`
- **.dmaError()** (3 connections) — `src/io/Acsi.hpp`
- **.markDmaRangeError()** (3 connections) — `src/io/Acsi.hpp`
- *... and 140 more nodes in this community*

## Relationships

- [Community 499](Community_499.md) (86 shared connections)
- [Community 26](Community_26.md) (64 shared connections)
- [Community 467](Community_467.md) (33 shared connections)
- [Community 103](Community_103.md) (21 shared connections)
- [Community 195](Community_195.md) (21 shared connections)
- [Community 69](Community_69.md) (8 shared connections)
- [Community 6](Community_6.md) (8 shared connections)
- [Community 96](Community_96.md) (6 shared connections)
- [Community 609](Community_609.md) (5 shared connections)
- [Community 446](Community_446.md) (5 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 57](Community_57.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 402 (80%)
- INFERRED: 102 (20%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*