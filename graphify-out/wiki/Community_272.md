# Community 272

> 56 nodes

## Key Concepts

- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **Chantier CLOSURE (Sync) — état de l'enquête** (14 connections) — `docs/CLOSURE_CHANTIER.md`
- **.runFrame()** (12 connections) — `src/core/Machine.hpp`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (5 connections) — `CHANGELOG.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **Cycle Timer B (2026-08-11 soir) — portage posé, activation à débugger** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **.timerBPosForLine()** (4 connections) — `src/core/Shifter.hpp`
- **Shifter::commitLinesBeforeBeam()** (4 connections) — `src/core/VideoCounter.cpp`
- **Cycle 6 (2026-08-12) — le hachis cerné : motifs de transitoires hors répertoire** (4 connections) — `docs/CLOSURE_CHANTIER.md`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Geometry** (3 connections) — `tools/libretro_frontend.py`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (3 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (3 connections) — `src/core/Shifter.hpp`
- **Les bandes de Super Hang-On : UNE trame de transitoire faisait sauter le cadre pendant 0,6 s (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- *... and 31 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (14 shared connections)
- [Community 176](Community_176.md) (7 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 396](Community_396.md) (6 shared connections)
- [Community 764](Community_764.md) (5 shared connections)
- [Community 248](Community_248.md) (5 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 222](Community_222.md) (3 shared connections)
- [Community 707](Community_707.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 71](Community_71.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `tools/libretro_frontend.py`

## Audit Trail

- EXTRACTED: 66 (47%)
- INFERRED: 73 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*