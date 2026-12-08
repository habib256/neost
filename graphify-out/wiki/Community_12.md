# Community 12

> 193 nodes

## Key Concepts

- **Fdc** (366 connections) — `src/io/Fdc.hpp`
- **.writeAcsi()** (18 connections) — `src/io/Fdc.hpp`
- **Fdc::acsiDmaTransfer()** (17 connections) — `src/io/Fdc.cpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **4. FDC / DMA disque / ACSI (fdc.c, floppy.c, floppies/*, hdc.c)** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **string** (9 connections)
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **.writeDmaAddressByte()** (6 connections) — `src/io/Fdc.hpp`
- **.mountAcsi()** (6 connections) — `src/io/Fdc.hpp`
- **4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.cyclesPerRev()** (5 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCurrentPosBytes()** (5 connections) — `src/io/Fdc.cpp`
- **Fdc::indexInit()** (5 connections) — `src/io/Fdc.cpp`
- **.setDriveEnabled()** (5 connections) — `src/io/Fdc.hpp`
- **Ncr5380** (4 connections) — `src/io/Fdc.hpp`
- *... and 168 more nodes in this community*

## Relationships

- [Community 44](Community_44.md) (78 shared connections)
- [Community 39](Community_39.md) (75 shared connections)
- [Community 627](Community_627.md) (36 shared connections)
- [Community 88](Community_88.md) (22 shared connections)
- [Community 241](Community_241.md) (13 shared connections)
- [Community 292](Community_292.md) (12 shared connections)
- [Community 103](Community_103.md) (11 shared connections)
- [Community 91](Community_91.md) (8 shared connections)
- [Community 96](Community_96.md) (8 shared connections)
- [Community 38](Community_38.md) (7 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 214](Community_214.md) (6 shared connections)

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

- EXTRACTED: 443 (74%)
- INFERRED: 154 (26%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*