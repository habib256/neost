# Community 558

> 17 nodes

## Key Concepts

- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdStePads()** (7 connections) — `src/core/Bus.hpp`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.peripheralReset()** (6 connections) — `src/core/Bus.hpp`
- **.wrStePads()** (5 connections) — `src/core/Bus.hpp`
- **Bus errors et décodage IO** (5 connections) — `docs/MAME_DIVERGENCES.md`
- **Socle matériel (2026-12-04)** (3 connections) — `docs/FALCON_BRINGUP.md`
- **2026-12-10 — Bus errors du TT et du Falcon rejoués, sources de grade A recensées** (2 connections) — `CHANGELOG.md`
- **Sources et usages dans NeoST** (2 connections) — `docs/HARDWARE_SOURCES.md`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Verrous du cœur : verdicts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Blitter** (1 connections) — `docs/MAME_DIVERGENCES.md`
- **Écarts qu'une source de rang supérieur tranche** (1 connections) — `docs/MAME_DIVERGENCES.md`

## Relationships

- [Community 100](Community_100.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 405](Community_405.md) (2 shared connections)
- [Community 49](Community_49.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 28](Community_28.md) (2 shared connections)
- [Community 7](Community_7.md) (1 shared connections)
- [Community 41](Community_41.md) (1 shared connections)
- [Community 130](Community_130.md) (1 shared connections)
- [Community 225](Community_225.md) (1 shared connections)
- [Community 480](Community_480.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`

## Audit Trail

- EXTRACTED: 24 (53%)
- INFERRED: 21 (47%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*