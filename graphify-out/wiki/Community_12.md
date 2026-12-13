# Community 12

> 210 nodes

## Key Concepts

- **Fdc** (371 connections) — `src/io/Fdc.hpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.nextSectorIDStx()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.bytesPerTrackStx()** (7 connections) — `src/io/Fdc.hpp`
- **.selectedFloppyInserted()** (7 connections) — `src/io/Fdc.hpp`
- **.densityFactor()** (6 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **Fdc::cyclesPerRev()** (6 connections) — `src/io/Fdc.cpp`
- **Fdc::indexCheckUpdate()** (6 connections) — `src/io/Fdc.cpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 185 more nodes in this community*

## Relationships

- [Community 499](Community_499.md) (91 shared connections)
- [Community 79](Community_79.md) (73 shared connections)
- [Community 214](Community_214.md) (35 shared connections)
- [Community 195](Community_195.md) (25 shared connections)
- [Community 103](Community_103.md) (19 shared connections)
- [Community 594](Community_594.md) (12 shared connections)
- [Community 142](Community_142.md) (10 shared connections)
- [Community 548](Community_548.md) (10 shared connections)
- [Community 76](Community_76.md) (9 shared connections)
- [Community 14](Community_14.md) (8 shared connections)
- [Community 543](Community_543.md) (7 shared connections)
- [Community 96](Community_96.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 476 (71%)
- INFERRED: 193 (29%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*