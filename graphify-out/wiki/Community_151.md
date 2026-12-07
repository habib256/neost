# Community 151

> 31 nodes

## Key Concepts

- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **VideoGlue::replayGlue()** (7 connections) — `src/core/VideoGlue.cpp`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.updateGlueState()** (6 connections) — `src/core/Shifter.hpp`
- **VideoGlue::liveGlueCatchUp()** (6 connections) — `src/core/VideoGlue.cpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.finishFrame()** (4 connections) — `src/core/Shifter.hpp`
- **.timerBPosForLine()** (4 connections) — `src/core/Shifter.hpp`
- **.startHBL()** (4 connections) — `src/core/Shifter.hpp`
- **glueLineLenFor()** (4 connections) — `src/core/VideoGlue.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (3 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (3 connections) — `src/core/Shifter.hpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (3 connections) — `CHANGELOG.md`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.finishFrame()** (2 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (2 connections) — `src/core/Shifter.hpp`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **lineGeom** (2 connections) — `src/core/Shifter.hpp`
- *... and 6 more nodes in this community*

## Relationships

- [Community 161](Community_161.md) (11 shared connections)
- [Community 5](Community_5.md) (10 shared connections)
- [Community 396](Community_396.md) (7 shared connections)
- [Community 62](Community_62.md) (4 shared connections)
- [Community 138](Community_138.md) (3 shared connections)
- [Community 39](Community_39.md) (3 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 154](Community_154.md) (2 shared connections)
- [Community 402](Community_402.md) (1 shared connections)
- [Community 41](Community_41.md) (1 shared connections)
- [Community 113](Community_113.md) (1 shared connections)
- [Community 461](Community_461.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`

## Audit Trail

- EXTRACTED: 38 (43%)
- INFERRED: 51 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*