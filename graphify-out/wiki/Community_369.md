# Community 369

> 12 nodes

## Key Concepts

- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.setDriveEnabled()** (4 connections) — `src/io/Fdc.hpp`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **La sélection de lecteur du PSG atteint enfin le FDC (`D-PSG`) (2026-08-25)** (3 connections) — `CHANGELOG.md`
- **Bug hunt : les 67 disques du dépôt passés au headless (2026-08-25)** (2 connections) — `CHANGELOG.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Scheduler** (1 connections)
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (9 shared connections)
- [Community 37](Community_37.md) (5 shared connections)
- [Community 276](Community_276.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 39](Community_39.md) (2 shared connections)
- [Community 27](Community_27.md) (1 shared connections)
- [Community 428](Community_428.md) (1 shared connections)
- [Community 496](Community_496.md) (1 shared connections)
- [Community 649](Community_649.md) (1 shared connections)
- [Community 306](Community_306.md) (1 shared connections)
- [Community 154](Community_154.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 18 (38%)
- INFERRED: 30 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*