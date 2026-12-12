# Community 272

> 40 nodes

## Key Concepts

- **Chantier CLOSURE (Sync) — état de l'enquête** (12 connections) — `docs/CLOSURE_CHANTIER.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **.finishFrame()** (6 connections) — `src/core/Shifter.hpp`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.updateGlueState()** (6 connections) — `src/core/Shifter.hpp`
- **Écarts ouverts** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.liveLineLength()** (5 connections) — `src/core/Shifter.hpp`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle Timer B (2026-08-11 soir) — portage posé, activation à débugger** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.writeVideoCounterByte()** (4 connections) — `src/core/Shifter.hpp`
- **Cycle 6 (2026-08-12) — le hachis cerné : motifs de transitoires hors répertoire** (4 connections) — `docs/CLOSURE_CHANTIER.md`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineLenEnv()** (3 connections) — `src/core/Shifter.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.timerBFrameCycleForLine()** (2 connections) — `src/core/Shifter.hpp`
- **.read()** (2 connections) — `src/core/Shifter.hpp`
- **2026-11-18 — Haute résolution sur moniteur couleur : trame noire** (2 connections) — `CHANGELOG.md`
- **Cycle 3 (2026-08-11 nuit) — GPIP convergé, le mécanisme de la file élucidé** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- *... and 15 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (11 shared connections)
- [Community 396](Community_396.md) (7 shared connections)
- [Community 242](Community_242.md) (6 shared connections)
- [Community 46](Community_46.md) (5 shared connections)
- [Community 354](Community_354.md) (4 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 481](Community_481.md) (2 shared connections)
- [Community 142](Community_142.md) (2 shared connections)
- [Community 213](Community_213.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 87](Community_87.md) (1 shared connections)
- [Community 130](Community_130.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 46 (47%)
- INFERRED: 51 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*