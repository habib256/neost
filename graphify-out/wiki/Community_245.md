# Community 245

> 24 nodes

## Key Concepts

- **Fdc::onFdcEvent()** (17 connections) — `src/io/Fdc.cpp`
- **Refermés** (11 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.refreshDriveSide()** (9 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.indexCheckUpdate()** (5 connections) — `src/io/Fdc.hpp`
- **.sectorsCountView()** (4 connections) — `src/io/StxImage.hpp`
- **.updateMotorStop()** (3 connections) — `src/io/Fdc.hpp`
- **.updateWriteSectors()** (3 connections) — `src/io/Fdc.hpp`
- **.updateWriteTrack()** (3 connections) — `src/io/Fdc.hpp`
- **La sélection de lecteur du PSG atteint enfin le FDC (`D-PSG`) (2026-08-25)** (3 connections) — `CHANGELOG.md`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (3 connections) — `docs/FX68K_BENCH.md`
- **.updateReadSectors()** (2 connections) — `src/io/Fdc.hpp`
- **.updateReadTrack()** (2 connections) — `src/io/Fdc.hpp`
- **.updateRestore()** (2 connections) — `src/io/Fdc.hpp`
- **.updateSeek()** (2 connections) — `src/io/Fdc.hpp`
- **.updateStep()** (2 connections) — `src/io/Fdc.hpp`
- **.lineLenEnv()** (2 connections) — `src/core/Shifter.hpp`
- **Bug hunt : les 67 disques du dépôt passés au headless (2026-08-25)** (2 connections) — `CHANGELOG.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Scheduler** (1 connections)
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (26 shared connections)
- [Community 206](Community_206.md) (6 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 27](Community_27.md) (1 shared connections)
- [Community 237](Community_237.md) (1 shared connections)
- [Community 207](Community_207.md) (1 shared connections)
- [Community 5](Community_5.md) (1 shared connections)
- [Community 621](Community_621.md) (1 shared connections)
- [Community 545](Community_545.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Shifter.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/StxImage.hpp`

## Audit Trail

- EXTRACTED: 43 (49%)
- INFERRED: 44 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*