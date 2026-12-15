# Community 272

> 41 nodes

## Key Concepts

- **Chantier CLOSURE (Sync) — état de l'enquête** (14 connections) — `docs/CLOSURE_CHANTIER.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (5 connections) — `CHANGELOG.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle Timer B (2026-08-11 soir) — portage posé, activation à débugger** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **.onTimerB()** (4 connections) — `src/core/Machine.hpp`
- **.timerBPosForLine()** (4 connections) — `src/core/Shifter.hpp`
- **Cycle 6 (2026-08-12) — le hachis cerné : motifs de transitoires hors répertoire** (4 connections) — `docs/CLOSURE_CHANTIER.md`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.onTimerB()** (2 connections) — `src/core/Machine.hpp`
- **.lineLenEnv()** (2 connections) — `src/core/Shifter.hpp`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.timerBFrameCycleForLine()** (2 connections) — `src/core/Shifter.hpp`
- **Cycle 3 (2026-08-11 nuit) — GPIP convergé, le mécanisme de la file élucidé** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle 7 (2026-11-12) — trames isolées du grand logo : le saut STOP perdait la phase du 68000** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- **PROCHAINE ÉTAPE (précise)** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- *... and 16 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (8 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 46](Community_46.md) (5 shared connections)
- [Community 169](Community_169.md) (5 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 396](Community_396.md) (4 shared connections)
- [Community 76](Community_76.md) (3 shared connections)
- [Community 803](Community_803.md) (2 shared connections)
- [Community 118](Community_118.md) (2 shared connections)
- [Community 381](Community_381.md) (1 shared connections)
- [Community 186](Community_186.md) (1 shared connections)
- [Community 130](Community_130.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 47 (51%)
- INFERRED: 46 (49%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*