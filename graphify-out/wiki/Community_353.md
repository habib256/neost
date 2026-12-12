# Community 353

> 36 nodes

## Key Concepts

- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **.recordColorWrite()** (9 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **Précision cycle — modèle, acquis, restant (oracle : Hatari)** (7 connections) — `docs/CYCLE_ACCURACY.md`
- **2. Le modèle d'Hatari (l'architecture cible)** (6 connections) — `docs/CYCLE_ACCURACY.md`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **Blitter** (5 connections) — `docs/IMPLEMENTED.md`
- **.commitScanline()** (4 connections) — `src/core/Shifter.hpp`
- **3. Ce qui est ACQUIS (phases 0-6 + extensions)** (4 connections) — `docs/CYCLE_ACCURACY.md`
- **Bus, bus error & cartouches de diagnostic** (4 connections) — `docs/IMPLEMENTED.md`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **Geometry** (3 connections) — `tools/libretro_frontend.py`
- **Ports, cartouches et clés** (3 connections) — `docs/IMPLEMENTED.md`
- **.supervisor()** (2 connections) — `src/core/Cpu68k.hpp`
- **.rollFrameInInstruction_()** (2 connections) — `src/core/Machine.hpp`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (2 connections) — `src/core/Shifter.hpp`
- **2026-12-10 — Tests BLiTTER de Cyprian : six sur six au pixel, bloquants de release** (2 connections) — `CHANGELOG.md`
- **P1 — Registres vidéo STE : 2 restes** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Restes vidéo « plan »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Précision « démos extrêmes »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **FPU MC68881** (2 connections) — `docs/IMPLEMENTED.md`
- **1. Pourquoi — le timing au cycle change le comportement** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.1 Une horloge globale, des compteurs par instruction (`cycles.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- *... and 11 more nodes in this community*

## Relationships

- [Community 27](Community_27.md) (4 shared connections)
- [Community 5](Community_5.md) (4 shared connections)
- [Community 186](Community_186.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 46](Community_46.md) (2 shared connections)
- [Community 155](Community_155.md) (2 shared connections)
- [Community 176](Community_176.md) (2 shared connections)
- [Community 230](Community_230.md) (2 shared connections)
- [Community 232](Community_232.md) (2 shared connections)
- [Community 214](Community_214.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `tools/libretro_frontend.py`

## Audit Trail

- EXTRACTED: 51 (56%)
- INFERRED: 40 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*