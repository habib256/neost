# Community 12

> 176 nodes

## Key Concepts

- **Fdc** (373 connections) — `src/io/Fdc.hpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **.refreshDriveSide()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **.selectedFloppyInserted()** (7 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.ttHdFloppy()** (5 connections) — `src/core/Bus.hpp`
- **.setDriveEnabled()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::updateTtDiskChange()** (5 connections) — `src/io/Fdc.cpp`
- **Ncr5380** (4 connections) — `src/io/Fdc.hpp`
- **.applyFastFdc()** (4 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (4 connections) — `src/io/Fdc.hpp`
- **.selectedDrive()** (4 connections) — `src/io/Fdc.hpp`
- **.readReg()** (4 connections) — `src/io/Ncr5380.hpp`
- **function** (4 connections)
- **.falconScsiDma()** (3 connections) — `src/io/Fdc.hpp`
- **.fdcClearIrq()** (3 connections) — `src/io/Fdc.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- *... and 151 more nodes in this community*

## Relationships

- [Community 499](Community_499.md) (86 shared connections)
- [Community 20](Community_20.md) (64 shared connections)
- [Community 451](Community_451.md) (31 shared connections)
- [Community 100](Community_100.md) (18 shared connections)
- [Community 54](Community_54.md) (10 shared connections)
- [Community 103](Community_103.md) (10 shared connections)
- [Community 693](Community_693.md) (9 shared connections)
- [Community 548](Community_548.md) (8 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 96](Community_96.md) (6 shared connections)
- [Community 481](Community_481.md) (6 shared connections)
- [Community 24](Community_24.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`

## Audit Trail

- EXTRACTED: 414 (79%)
- INFERRED: 110 (21%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*