# Community 303

> 36 nodes

## Key Concepts

- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.onHbl()** (11 connections) — `src/core/Machine.hpp`
- **.videoCounter()** (9 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **Démos Falcon et TT (2026-12-04)** (6 connections) — `docs/CASE_STUDIES.md`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **Shifter::lineLenEnv()** (4 connections) — `src/core/Shifter.cpp`
- **Sonolumineszenz et Electric Night : la VBL du VIDEL au VBB (2026-12-09)** (4 connections) — `docs/CASE_STUDIES.md`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **A32 : l'état du compteur vidéo n'est plus écrit que par ses méthodes (2026-11-11)** (3 connections) — `CHANGELOG.md`
- **P1 — Registres vidéo STE : 2 restes** (3 connections) — `docs/CYCLE_ACCURACY.md`
- *... and 11 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (11 shared connections)
- [Community 46](Community_46.md) (9 shared connections)
- [Community 248](Community_248.md) (8 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 359](Community_359.md) (4 shared connections)
- [Community 212](Community_212.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 319](Community_319.md) (3 shared connections)
- [Community 102](Community_102.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CASE_STUDIES.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`

## Audit Trail

- EXTRACTED: 47 (35%)
- INFERRED: 89 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*