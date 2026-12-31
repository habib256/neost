# Community 171

> 29 nodes

## Key Concepts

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
- **.liveLineLength()** (5 connections) — `src/core/Shifter.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.writeVideoCounterByte()** (4 connections) — `src/core/Shifter.hpp`
- **.startHBL()** (4 connections) — `src/core/Shifter.hpp`
- **glueLineLenFor()** (4 connections) — `src/core/VideoGlue.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Synchronisation CPU dans Vector Rally et Obsession** (4 connections) — `docs/LIBRETRO.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **.detectPhaseScroll()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **Fin de trame du Shifter dans Vector Rally** (3 connections) — `docs/LIBRETRO.md`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.read()** (2 connections) — `src/core/Shifter.hpp`
- *... and 4 more nodes in this community*

## Relationships

- [Community 95](Community_95.md) (13 shared connections)
- [Community 5](Community_5.md) (11 shared connections)
- [Community 396](Community_396.md) (8 shared connections)
- [Community 325](Community_325.md) (4 shared connections)
- [Community 382](Community_382.md) (3 shared connections)
- [Community 757](Community_757.md) (3 shared connections)
- [Community 20](Community_20.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 272](Community_272.md) (2 shared connections)
- [Community 244](Community_244.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 125](Community_125.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/LIBRETRO.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`

## Audit Trail

- EXTRACTED: 37 (37%)
- INFERRED: 62 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*