# Community 12

> 179 nodes

## Key Concepts

- **Fdc** (366 connections) — `src/io/Fdc.hpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **Fdc::onFalconScsiEvent()** (9 connections) — `src/io/Fdc.cpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.emitSound()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **Fdc::refreshDriveSide()** (7 connections) — `src/io/Fdc.cpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.indexInit()** (6 connections) — `src/io/Fdc.hpp`
- **.setMediaPathResolver()** (6 connections) — `src/io/Fdc.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (6 connections) — `CHANGELOG.md`
- **.falconScsiDmaReady()** (5 connections) — `src/io/Fdc.hpp`
- **.falconScsiRead()** (5 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (5 connections) — `src/io/Fdc.hpp`
- **.syncFalconScsiIrq()** (5 connections) — `src/io/Fdc.hpp`
- **.updateTtDiskChange()** (5 connections) — `src/io/Fdc.hpp`
- **.setDriveEnabled()** (5 connections) — `src/io/Fdc.hpp`
- **Fdc::updateMotorStop()** (5 connections) — `src/io/Fdc.cpp`
- **Fdc::updateTtDiskChange()** (5 connections) — `src/io/Fdc.cpp`
- *... and 154 more nodes in this community*

## Relationships

- [Community 37](Community_37.md) (119 shared connections)
- [Community 467](Community_467.md) (33 shared connections)
- [Community 9](Community_9.md) (30 shared connections)
- [Community 100](Community_100.md) (17 shared connections)
- [Community 399](Community_399.md) (16 shared connections)
- [Community 136](Community_136.md) (10 shared connections)
- [Community 6](Community_6.md) (9 shared connections)
- [Community 158](Community_158.md) (8 shared connections)
- [Community 103](Community_103.md) (8 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 96](Community_96.md) (6 shared connections)
- [Community 88](Community_88.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Acsi.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 421 (75%)
- INFERRED: 140 (25%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*