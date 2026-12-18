# Community 287

> 22 nodes

## Key Concepts

- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.finishFrame()** (8 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Écarts ouverts** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.liveLineLength()** (5 connections) — `src/core/Shifter.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.renderLineStart()** (4 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (4 connections) — `src/core/Shifter.hpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Synchronisation CPU dans Vector Rally et Obsession** (4 connections) — `docs/LIBRETRO.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **Fin de trame du Shifter dans Vector Rally** (3 connections) — `docs/LIBRETRO.md`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.read()** (2 connections) — `src/core/Shifter.hpp`
- **2026-11-18 — Haute résolution sur moniteur couleur : trame noire** (2 connections) — `CHANGELOG.md`
- **Faux positifs** (2 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 5](Community_5.md) (10 shared connections)
- [Community 46](Community_46.md) (8 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 248](Community_248.md) (4 shared connections)
- [Community 803](Community_803.md) (4 shared connections)
- [Community 823](Community_823.md) (4 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 272](Community_272.md) (2 shared connections)
- [Community 481](Community_481.md) (2 shared connections)
- [Community 6](Community_6.md) (1 shared connections)
- [Community 155](Community_155.md) (1 shared connections)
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

- EXTRACTED: 30 (38%)
- INFERRED: 50 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*