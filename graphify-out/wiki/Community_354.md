# Community 354

> 21 nodes

## Key Concepts

- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (6 connections) — `CHANGELOG.md`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **.refreshDriveSide()** (3 connections) — `src/io/Fdc.hpp`
- **.densityFactor()** (2 connections) — `src/io/Fdc.hpp`
- **.fifoPull()** (2 connections) — `src/io/Fdc.hpp`
- **.foundIdHasNoData()** (2 connections) — `src/io/Fdc.hpp`
- **.indexCheckUpdate()** (2 connections) — `src/io/Fdc.hpp`
- **.onFdcEvent()** (2 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (2 connections) — `src/io/Fdc.hpp`
- **.updateWriteSectors()** (2 connections) — `src/io/Fdc.hpp`
- **.updateWriteTrack()** (2 connections) — `src/io/Fdc.hpp`
- **.writeTrackStx()** (2 connections) — `src/io/Fdc.hpp`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Scheduler** (1 connections)
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (21 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 499](Community_499.md) (4 shared connections)
- [Community 67](Community_67.md) (3 shared connections)
- [Community 127](Community_127.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 27](Community_27.md) (1 shared connections)
- [Community 86](Community_86.md) (1 shared connections)
- [Community 76](Community_76.md) (1 shared connections)
- [Community 152](Community_152.md) (1 shared connections)
- [Community 405](Community_405.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 25 (35%)
- INFERRED: 46 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*