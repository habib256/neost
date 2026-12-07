# Community 154

> 37 nodes

## Key Concepts

- **Chantier CLOSURE (Sync) — état de l'enquête** (12 connections) — `docs/CLOSURE_CHANTIER.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.updateGlueState()** (6 connections) — `src/core/Shifter.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle Timer B (2026-08-11 soir) — portage posé, activation à débugger** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.finishFrame()** (4 connections) — `src/core/Shifter.hpp`
- **Cycle 6 (2026-08-12) — le hachis cerné : motifs de transitoires hors répertoire** (4 connections) — `docs/CLOSURE_CHANTIER.md`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (3 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (3 connections) — `src/core/Shifter.hpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (3 connections) — `CHANGELOG.md`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.lineLenEnv()** (2 connections) — `src/core/Shifter.hpp`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.timerBFrameCycleForLine()** (2 connections) — `src/core/Shifter.hpp`
- **Cycle 7 (2026-11-12) — trames isolées du grand logo : le saut STOP perdait la phase du 68000** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- **PROCHAINE ÉTAPE (précise)** (2 connections) — `docs/CLOSURE_CHANTIER.md`
- **Faux positifs** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 12 more nodes in this community*

## Relationships

- [Community 161](Community_161.md) (12 shared connections)
- [Community 5](Community_5.md) (9 shared connections)
- [Community 396](Community_396.md) (4 shared connections)
- [Community 138](Community_138.md) (3 shared connections)
- [Community 360](Community_360.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 36](Community_36.md) (1 shared connections)
- [Community 113](Community_113.md) (1 shared connections)
- [Community 130](Community_130.md) (1 shared connections)
- [Community 71](Community_71.md) (1 shared connections)
- [Community 7](Community_7.md) (1 shared connections)
- [Community 232](Community_232.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 43 (54%)
- INFERRED: 37 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*