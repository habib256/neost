# Community 369

> 12 nodes

## Key Concepts

- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.rdStePads()** (5 connections) — `src/core/Bus.hpp`
- **.wrStePads()** (5 connections) — `src/core/Bus.hpp`
- **Bus errors et décodage IO** (5 connections) — `docs/MAME_DIVERGENCES.md`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Verrous du cœur : verdicts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Blitter** (1 connections) — `docs/MAME_DIVERGENCES.md`
- **Écarts qu'une source de rang supérieur tranche** (1 connections) — `docs/MAME_DIVERGENCES.md`

## Relationships

- [Community 14](Community_14.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 82](Community_82.md) (3 shared connections)
- [Community 359](Community_359.md) (2 shared connections)
- [Community 402](Community_402.md) (2 shared connections)
- [Community 28](Community_28.md) (1 shared connections)
- [Community 37](Community_37.md) (1 shared connections)
- [Community 360](Community_360.md) (1 shared connections)
- [Community 284](Community_284.md) (1 shared connections)
- [Community 232](Community_232.md) (1 shared connections)
- [Community 212](Community_212.md) (1 shared connections)
- [Community 6](Community_6.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`

## Audit Trail

- EXTRACTED: 20 (61%)
- INFERRED: 13 (39%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*