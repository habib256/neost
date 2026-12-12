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
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **Refermés** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **.selectedFloppyInserted()** (7 connections) — `src/io/Fdc.hpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosBytes()** (5 connections) — `src/io/Fdc.cpp`
- **.setDriveEnabled()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.cpp`
- **Fdc::updateTtDiskChange()** (5 connections) — `src/io/Fdc.cpp`
- **.setFdcLine()** (5 connections) — `src/io/Mfp.hpp`
- **Ncr5380** (4 connections) — `src/io/Fdc.hpp`
- **.applyFastFdc()** (4 connections) — `src/io/Fdc.hpp`
- **.clearHdcIrq()** (4 connections) — `src/io/Fdc.hpp`
- *... and 170 more nodes in this community*

## Relationships

- [Community 499](Community_499.md) (109 shared connections)
- [Community 26](Community_26.md) (38 shared connections)
- [Community 467](Community_467.md) (34 shared connections)
- [Community 195](Community_195.md) (26 shared connections)
- [Community 103](Community_103.md) (21 shared connections)
- [Community 609](Community_609.md) (17 shared connections)
- [Community 6](Community_6.md) (16 shared connections)
- [Community 54](Community_54.md) (13 shared connections)
- [Community 371](Community_371.md) (8 shared connections)
- [Community 548](Community_548.md) (7 shared connections)
- [Community 402](Community_402.md) (6 shared connections)
- [Community 96](Community_96.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 447 (74%)
- INFERRED: 153 (26%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*