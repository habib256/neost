# Community 154

> 30 nodes

## Key Concepts

- **Chantier CLOSURE (Sync) — état de l'enquête** (12 connections) — `docs/CLOSURE_CHANTIER.md`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.onTimerB()** (5 connections) — `src/core/Machine.hpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (5 connections) — `CHANGELOG.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle Timer B (2026-08-11 soir) — portage posé, activation à débugger** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **.timerBPosForLine()** (4 connections) — `src/core/Shifter.hpp`
- **Cycle 6 (2026-08-12) — le hachis cerné : motifs de transitoires hors répertoire** (4 connections) — `docs/CLOSURE_CHANTIER.md`
- **.lineLenEnv()** (3 connections) — `src/core/Shifter.hpp`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.timerBFrameCycleForLine()** (2 connections) — `src/core/Shifter.hpp`
- **Cycle 3 (2026-08-11 nuit) — GPIP convergé, le mécanisme de la file élucidé** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle 7 (2026-11-12) — trames isolées du grand logo : le saut STOP perdait la phase du 68000** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- **PROCHAINE ÉTAPE (précise)** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- **Faux positifs** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Chaîne déductive — ce qui est PROUVÉ (2026-08-11)** (1 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle 4 (2026-08-12) — LA CHAÎNE CAUSALE COMPLÈTE, au cycle près** (1 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle 6 — addendum : logo d'intro (kSnapLead)** (1 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle 6 — confirmations finales (couleurs décalées)** (1 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle 6 — RÉSOLUTION : le port manquant du scroll hardware STF (X-DISTING)** (1 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle Timer B, suite (débogage) — état précis** (1 connections) — `docs/CLOSURE_CHANTIER.md`
- **Diags ajoutés au Cycle 5** (1 connections) — `docs/CLOSURE_CHANTIER.md`
- *... and 5 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (5 shared connections)
- [Community 5](Community_5.md) (5 shared connections)
- [Community 371](Community_371.md) (3 shared connections)
- [Community 70](Community_70.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 37](Community_37.md) (2 shared connections)
- [Community 10](Community_10.md) (1 shared connections)
- [Community 12](Community_12.md) (1 shared connections)
- [Community 373](Community_373.md) (1 shared connections)
- [Community 214](Community_214.md) (1 shared connections)
- [Community 232](Community_232.md) (1 shared connections)
- [Community 27](Community_27.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 35 (59%)
- INFERRED: 24 (41%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*