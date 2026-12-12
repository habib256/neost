# Community 12

> 153 nodes

## Key Concepts

- **Fdc** (322 connections) — `src/io/Fdc.hpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Écarts voulus — socle, bus, FDC (ne pas réaligner)** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **.nextSectorIDStx()** (8 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **.bytesPerTrackStx()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusChained()** (7 connections) — `src/io/Fdc.hpp`
- **.fdcToBusCycles()** (7 connections) — `src/io/Fdc.hpp`
- **fdcClockHz()** (7 connections) — `src/io/Fdc.cpp`
- **.densityFactor()** (6 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **Fdc::cyclesPerRev()** (6 connections) — `src/io/Fdc.cpp`
- **Fdc::indexCheckUpdate()** (6 connections) — `src/io/Fdc.cpp`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.captureTurn()** (5 connections) — `src/io/Fdc.hpp`
- **.cyclesPerRev()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- *... and 128 more nodes in this community*

## Relationships

- [Community 499](Community_499.md) (81 shared connections)
- [Community 26](Community_26.md) (70 shared connections)
- [Community 467](Community_467.md) (35 shared connections)
- [Community 195](Community_195.md) (22 shared connections)
- [Community 103](Community_103.md) (15 shared connections)
- [Community 609](Community_609.md) (13 shared connections)
- [Community 54](Community_54.md) (10 shared connections)
- [Community 7](Community_7.md) (8 shared connections)
- [Community 548](Community_548.md) (7 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 475](Community_475.md) (5 shared connections)
- [Community 371](Community_371.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Machine.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/Scc.hpp`

## Audit Trail

- EXTRACTED: 408 (75%)
- INFERRED: 139 (25%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*