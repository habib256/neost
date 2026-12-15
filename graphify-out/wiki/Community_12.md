# Community 12

> 201 nodes

## Key Concepts

- **Fdc** (373 connections) — `src/io/Fdc.hpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **FDC WD1772 et DMA** (14 connections) — `docs/MAME_DIVERGENCES.md`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **string** (9 connections)
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.mountAcsi()** (6 connections) — `src/io/Fdc.hpp`
- **.selectedFloppyInserted()** (6 connections) — `src/io/Fdc.hpp`
- **.setMediaPathResolver()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.updateTtDiskChange()** (5 connections) — `src/io/Fdc.hpp`
- **.ttHdFloppy()** (5 connections) — `src/core/Bus.hpp`
- **.setDriveEnabled()** (5 connections) — `src/io/Fdc.hpp`
- *... and 176 more nodes in this community*

## Relationships

- [Community 52](Community_52.md) (125 shared connections)
- [Community 230](Community_230.md) (38 shared connections)
- [Community 499](Community_499.md) (26 shared connections)
- [Community 103](Community_103.md) (22 shared connections)
- [Community 20](Community_20.md) (16 shared connections)
- [Community 236](Community_236.md) (13 shared connections)
- [Community 382](Community_382.md) (10 shared connections)
- [Community 169](Community_169.md) (10 shared connections)
- [Community 241](Community_241.md) (8 shared connections)
- [Community 548](Community_548.md) (8 shared connections)
- [Community 96](Community_96.md) (6 shared connections)
- [Community 292](Community_292.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_AUTOMATION.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 439 (72%)
- INFERRED: 169 (28%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*