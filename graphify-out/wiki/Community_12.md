# Community 12

> 181 nodes

## Key Concepts

- **Fdc** (371 connections) — `src/io/Fdc.hpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **string** (9 connections)
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.emitSound()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **Fdc::refreshDriveSide()** (7 connections) — `src/io/Fdc.cpp`
- **.selectedFloppyInserted()** (7 connections) — `src/io/Fdc.hpp`
- **.indexInit()** (6 connections) — `src/io/Fdc.hpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **Fdc::indexCheckUpdate()** (6 connections) — `src/io/Fdc.cpp`
- **.mountAcsi()** (6 connections) — `src/io/Fdc.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (6 connections) — `CHANGELOG.md`
- **.cyclesPerRev()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.indexIncrease()** (5 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (5 connections) — `src/io/Fdc.hpp`
- **.updateTtDiskChange()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::indexInit()** (5 connections) — `src/io/Fdc.cpp`
- *... and 156 more nodes in this community*

## Relationships

- [Community 354](Community_354.md) (109 shared connections)
- [Community 187](Community_187.md) (33 shared connections)
- [Community 195](Community_195.md) (32 shared connections)
- [Community 499](Community_499.md) (28 shared connections)
- [Community 580](Community_580.md) (12 shared connections)
- [Community 172](Community_172.md) (10 shared connections)
- [Community 159](Community_159.md) (9 shared connections)
- [Community 103](Community_103.md) (9 shared connections)
- [Community 764](Community_764.md) (7 shared connections)
- [Community 96](Community_96.md) (6 shared connections)
- [Community 48](Community_48.md) (6 shared connections)
- [Community 14](Community_14.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 447 (78%)
- INFERRED: 128 (22%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*