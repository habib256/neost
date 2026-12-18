# Community 162

> 33 nodes

## Key Concepts

- **.write8Impl()** (18 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.finishFrame()** (8 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **VideoGlue::replayGlue()** (7 connections) — `src/core/VideoGlue.cpp`
- **Écarts ouverts** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.updateGlueState()** (6 connections) — `src/core/Shifter.hpp`
- **VideoGlue::liveGlueCatchUp()** (6 connections) — `src/core/VideoGlue.cpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **Synchronisation CPU dans Vector Rally et Obsession** (5 connections) — `docs/LIBRETRO.md`
- **.renderLineStart()** (4 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (4 connections) — `src/core/Shifter.hpp`
- **.startHBL()** (4 connections) — `src/core/Shifter.hpp`
- **glueLineLenFor()** (4 connections) — `src/core/VideoGlue.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.detectPhaseScroll()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **Fin de trame du Shifter dans Vector Rally** (3 connections) — `docs/LIBRETRO.md`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- *... and 8 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (14 shared connections)
- [Community 803](Community_803.md) (10 shared connections)
- [Community 396](Community_396.md) (8 shared connections)
- [Community 46](Community_46.md) (6 shared connections)
- [Community 319](Community_319.md) (4 shared connections)
- [Community 248](Community_248.md) (4 shared connections)
- [Community 562](Community_562.md) (4 shared connections)
- [Community 48](Community_48.md) (4 shared connections)
- [Community 272](Community_272.md) (3 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 130](Community_130.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/LIBRETRO.md`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`

## Audit Trail

- EXTRACTED: 42 (33%)
- INFERRED: 86 (67%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*