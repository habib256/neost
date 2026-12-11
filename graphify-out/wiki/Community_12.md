# Community 12

> 188 nodes

## Key Concepts

- **Fdc** (367 connections) — `src/io/Fdc.hpp`
- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.nowCyc()** (15 connections) — `src/io/Fdc.hpp`
- **.executeCommand()** (13 connections) — `src/io/Fdc.hpp`
- **.fdcSetIrq()** (11 connections) — `src/io/Fdc.hpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.setIntrqLine()** (10 connections) — `src/io/Fdc.hpp`
- **.dmaFixtureTransfer()** (8 connections) — `src/io/Fdc.hpp`
- **.nextSectorIDStx()** (8 connections) — `src/io/Fdc.hpp`
- **Fdc::falconScsiDma()** (8 connections) — `src/io/Fdc.cpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.bytesPerTrackStx()** (7 connections) — `src/io/Fdc.hpp`
- **Fdc::fifoPull()** (7 connections) — `src/io/Fdc.cpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.densityFactor()** (6 connections) — `src/io/Fdc.hpp`
- **.falconScsiWrite()** (6 connections) — `src/io/Fdc.hpp`
- **.onCpuSpeedChange()** (6 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **Fdc::cyclesPerRev()** (6 connections) — `src/io/Fdc.cpp`
- **.busToFdcCycles()** (5 connections) — `src/io/Fdc.hpp`
- **.captureTurn()** (5 connections) — `src/io/Fdc.hpp`
- **.cyclesPerRev()** (5 connections) — `src/io/Fdc.hpp`
- *... and 163 more nodes in this community*

## Relationships

- [Community 9](Community_9.md) (85 shared connections)
- [Community 52](Community_52.md) (71 shared connections)
- [Community 621](Community_621.md) (35 shared connections)
- [Community 264](Community_264.md) (18 shared connections)
- [Community 103](Community_103.md) (15 shared connections)
- [Community 467](Community_467.md) (12 shared connections)
- [Community 189](Community_189.md) (11 shared connections)
- [Community 67](Community_67.md) (9 shared connections)
- [Community 19](Community_19.md) (8 shared connections)
- [Community 20](Community_20.md) (8 shared connections)
- [Community 504](Community_504.md) (7 shared connections)
- [Community 96](Community_96.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ncr5380.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 447 (74%)
- INFERRED: 158 (26%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*