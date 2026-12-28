# Community 12

> 181 nodes

## Key Concepts

- **Fdc** (340 connections) — `src/io/Fdc.hpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (18 connections) — `src/io/Fdc.cpp`
- **.nowCyc()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **dmaAddressMask()** (12 connections) — `src/io/Fdc.cpp`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billDmaCycles()** (11 connections) — `src/io/Fdc.hpp`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **Fdc::onFalconScsiEvent()** (10 connections) — `src/io/Fdc.cpp`
- **Fdc::refreshDriveSide()** (10 connections) — `src/io/Fdc.cpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (9 connections) — `src/io/Fdc.cpp`
- **string** (9 connections)
- **.cyclesPerRev()** (8 connections) — `src/io/Fdc.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.rescaleIndex()** (7 connections) — `src/io/Fdc.hpp`
- **.emitSound()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.fdcToBusChained()** (6 connections) — `src/io/Fdc.hpp`
- *... and 156 more nodes in this community*

## Relationships

- [Community 683](Community_683.md) (98 shared connections)
- [Community 86](Community_86.md) (82 shared connections)
- [Community 48](Community_48.md) (35 shared connections)
- [Community 103](Community_103.md) (19 shared connections)
- [Community 264](Community_264.md) (15 shared connections)
- [Community 76](Community_76.md) (13 shared connections)
- [Community 355](Community_355.md) (13 shared connections)
- [Community 548](Community_548.md) (9 shared connections)
- [Community 41](Community_41.md) (9 shared connections)
- [Community 49](Community_49.md) (8 shared connections)
- [Community 292](Community_292.md) (8 shared connections)
- [Community 57](Community_57.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 487 (70%)
- INFERRED: 210 (30%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*