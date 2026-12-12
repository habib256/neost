# Community 272

> 36 nodes

## Key Concepts

- **Chantier CLOSURE (Sync) — état de l'enquête** (12 connections) — `docs/CLOSURE_CHANTIER.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle Timer B (2026-08-11 soir) — portage posé, activation à débugger** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle 6 (2026-08-12) — le hachis cerné : motifs de transitoires hors répertoire** (4 connections) — `docs/CLOSURE_CHANTIER.md`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.lineLenEnv()** (2 connections) — `src/core/Shifter.hpp`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.timerBFrameCycleForLine()** (2 connections) — `src/core/Shifter.hpp`
- **Cycle 3 (2026-08-11 nuit) — GPIP convergé, le mécanisme de la file élucidé** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle 7 (2026-11-12) — trames isolées du grand logo : le saut STOP perdait la phase du 68000** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- **PROCHAINE ÉTAPE (précise)** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- **P2 — Restes vidéo « plan »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **Faux positifs** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Chaîne déductive — ce qui est PROUVÉ (2026-08-11)** (1 connections) — `docs/CLOSURE_CHANTIER.md`
- *... and 11 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (7 shared connections)
- [Community 242](Community_242.md) (5 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 255](Community_255.md) (2 shared connections)
- [Community 46](Community_46.md) (2 shared connections)
- [Community 481](Community_481.md) (2 shared connections)
- [Community 353](Community_353.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 113](Community_113.md) (1 shared connections)
- [Community 71](Community_71.md) (1 shared connections)
- [Community 175](Community_175.md) (1 shared connections)

## Source Files

- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 39 (51%)
- INFERRED: 37 (49%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*