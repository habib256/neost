# Community 272

> 47 nodes

## Key Concepts

- **Chantier CLOSURE (Sync) — état de l'enquête** (14 connections) — `docs/CLOSURE_CHANTIER.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.finishFrame()** (7 connections) — `src/core/Shifter.hpp`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Écarts ouverts** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **P2 — Datation d'événements localisée** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.flushIrqUpdate()** (5 connections) — `src/io/Mfp.hpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (5 connections) — `CHANGELOG.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle Timer B (2026-08-11 soir) — portage posé, activation à débugger** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.renderLineStart()** (4 connections) — `src/core/Shifter.hpp`
- **.timerBPosForLine()** (4 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (4 connections) — `src/core/Shifter.hpp`
- **Cycle 6 (2026-08-12) — le hachis cerné : motifs de transitoires hors répertoire** (4 connections) — `docs/CLOSURE_CHANTIER.md`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.onTimerB()** (2 connections) — `src/core/Machine.hpp`
- *... and 22 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (13 shared connections)
- [Community 576](Community_576.md) (10 shared connections)
- [Community 6](Community_6.md) (8 shared connections)
- [Community 46](Community_46.md) (5 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 451](Community_451.md) (1 shared connections)
- [Community 113](Community_113.md) (1 shared connections)
- [Community 155](Community_155.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 55 (47%)
- INFERRED: 63 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*