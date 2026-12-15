# Community 182

> 29 nodes

## Key Concepts

- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.onSlice()** (9 connections) — `src/core/Blitter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.finishFrame()** (7 connections) — `src/core/Shifter.hpp`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Écarts ouverts** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **P2 — Datation d'événements localisée** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **Synchronisation CPU dans Vector Rally et Obsession** (5 connections) — `docs/LIBRETRO.md`
- **.renderLineStart()** (4 connections) — `src/core/Shifter.hpp`
- **.timerBPosForLine()** (4 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (4 connections) — `src/core/Shifter.hpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (4 connections) — `CHANGELOG.md`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **Audit de cartographie Hatari ↔ NeoST — tables du 2026-07-08 (archive)** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **Coût des accès du blitter après entraînement PGO** (3 connections) — `docs/LIBRETRO.md`
- **Fin de trame du Shifter dans Vector Rally** (3 connections) — `docs/LIBRETRO.md`
- *... and 4 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (10 shared connections)
- [Community 46](Community_46.md) (7 shared connections)
- [Community 803](Community_803.md) (5 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 268](Community_268.md) (3 shared connections)
- [Community 49](Community_49.md) (3 shared connections)
- [Community 381](Community_381.md) (3 shared connections)
- [Community 272](Community_272.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/LIBRETRO.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 41 (39%)
- INFERRED: 64 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*