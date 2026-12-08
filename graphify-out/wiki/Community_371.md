# Community 371

> 49 nodes

## Key Concepts

- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.videoCounter()** (10 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **Précision cycle — modèle, acquis, restant (oracle : Hatari)** (7 connections) — `docs/CYCLE_ACCURACY.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **2. Le modèle d'Hatari (l'architecture cible)** (6 connections) — `docs/CYCLE_ACCURACY.md`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **.commitScanline()** (4 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (4 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **3. Ce qui est ACQUIS (phases 0-6 + extensions)** (4 connections) — `docs/CYCLE_ACCURACY.md`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Geometry** (3 connections) — `tools/libretro_frontend.py`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- *... and 24 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (12 shared connections)
- [Community 138](Community_138.md) (9 shared connections)
- [Community 70](Community_70.md) (8 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 396](Community_396.md) (6 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 153](Community_153.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 399](Community_399.md) (2 shared connections)
- [Community 189](Community_189.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`
- `tools/libretro_frontend.py`

## Audit Trail

- EXTRACTED: 59 (40%)
- INFERRED: 87 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*