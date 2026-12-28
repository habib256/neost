# Community 683

> 12 nodes

## Key Concepts

- **.billDmaCycles()** (11 connections) — `src/io/Fdc.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **Fdc::flushPartialFifo()** (5 connections) — `src/io/Fdc.cpp`
- **La sélection de lecteur du PSG atteint enfin le FDC (`D-PSG`) (2026-08-25)** (3 connections) — `CHANGELOG.md`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (3 connections) — `docs/FX68K_BENCH.md`
- **Bug hunt : les 67 disques du dépôt passés au headless (2026-08-25)** (2 connections) — `CHANGELOG.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Scheduler** (1 connections)
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (12 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 264](Community_264.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 705](Community_705.md) (2 shared connections)
- [Community 756](Community_756.md) (1 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 27](Community_27.md) (1 shared connections)
- [Community 38](Community_38.md) (1 shared connections)
- [Community 837](Community_837.md) (1 shared connections)
- [Community 57](Community_57.md) (1 shared connections)
- [Community 127](Community_127.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 21 (43%)
- INFERRED: 28 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*