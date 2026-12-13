# Community 354

> 18 nodes

## Key Concepts

- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.refreshDriveSide()** (6 connections) — `src/io/Fdc.hpp`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **.registerWait()** (3 connections) — `src/io/Fdc.hpp`
- **La sélection de lecteur du PSG atteint enfin le FDC (`D-PSG`) (2026-08-25)** (3 connections) — `CHANGELOG.md`
- **.densityFactor()** (2 connections) — `src/io/Fdc.hpp`
- **.fifoPull()** (2 connections) — `src/io/Fdc.hpp`
- **.foundIdHasNoData()** (2 connections) — `src/io/Fdc.hpp`
- **.onFdcEvent()** (2 connections) — `src/io/Fdc.hpp`
- **.writeTrackStx()** (2 connections) — `src/io/Fdc.hpp`
- **Bug hunt : les 67 disques du dépôt passés au headless (2026-08-25)** (2 connections) — `CHANGELOG.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Scheduler** (1 connections)
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (10 shared connections)
- [Community 499](Community_499.md) (5 shared connections)
- [Community 79](Community_79.md) (5 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 252](Community_252.md) (2 shared connections)
- [Community 298](Community_298.md) (2 shared connections)
- [Community 27](Community_27.md) (1 shared connections)
- [Community 154](Community_154.md) (1 shared connections)
- [Community 214](Community_214.md) (1 shared connections)
- [Community 272](Community_272.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 23 (37%)
- INFERRED: 40 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*