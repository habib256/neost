# Community 272

> 44 nodes

## Key Concepts

- **Chantier CLOSURE (Sync) — état de l'enquête** (14 connections) — `docs/CLOSURE_CHANTIER.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.finishFrame()** (8 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Écarts ouverts** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle Timer B (2026-08-11 soir) — portage posé, activation à débugger** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **Synchronisation CPU dans Vector Rally et Obsession** (5 connections) — `docs/LIBRETRO.md`
- **.renderLineStart()** (4 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (4 connections) — `src/core/Shifter.hpp`
- **Cycle 6 (2026-08-12) — le hachis cerné : motifs de transitoires hors répertoire** (4 connections) — `docs/CLOSURE_CHANTIER.md`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineLenEnv()** (3 connections) — `src/core/Shifter.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **Fin de trame du Shifter dans Vector Rally** (3 connections) — `docs/LIBRETRO.md`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.timerBFrameCycleForLine()** (2 connections) — `src/core/Shifter.hpp`
- **.read()** (2 connections) — `src/core/Shifter.hpp`
- *... and 19 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (11 shared connections)
- [Community 803](Community_803.md) (8 shared connections)
- [Community 46](Community_46.md) (6 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 823](Community_823.md) (4 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 155](Community_155.md) (1 shared connections)
- [Community 24](Community_24.md) (1 shared connections)
- [Community 248](Community_248.md) (1 shared connections)
- [Community 130](Community_130.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/LIBRETRO.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 50 (47%)
- INFERRED: 56 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*