# Community 332

> 15 nodes

## Key Concepts

- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (6 connections) — `CHANGELOG.md`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (4 connections) — `docs/FX68K_BENCH.md`
- **.densityFactor()** (2 connections) — `src/io/Fdc.hpp`
- **.fifoPull()** (2 connections) — `src/io/Fdc.hpp`
- **.foundIdHasNoData()** (2 connections) — `src/io/Fdc.hpp`
- **.onFdcEvent()** (2 connections) — `src/io/Fdc.hpp`
- **.registerWait()** (2 connections) — `src/io/Fdc.hpp`
- **.writeTrackStx()** (2 connections) — `src/io/Fdc.hpp`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Scheduler** (1 connections)
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 12](Community_12.md) (10 shared connections)
- [Community 23](Community_23.md) (5 shared connections)
- [Community 37](Community_37.md) (3 shared connections)
- [Community 44](Community_44.md) (3 shared connections)
- [Community 452](Community_452.md) (2 shared connections)
- [Community 9](Community_9.md) (2 shared connections)
- [Community 117](Community_117.md) (2 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 27](Community_27.md) (1 shared connections)
- [Community 39](Community_39.md) (1 shared connections)
- [Community 317](Community_317.md) (1 shared connections)
- [Community 130](Community_130.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 19 (36%)
- INFERRED: 34 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*