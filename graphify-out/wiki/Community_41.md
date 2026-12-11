# Community 41

> 40 nodes

## Key Concepts

- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.videoCounter()** (10 connections) — `src/core/Shifter.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Shifter::writeVideoCounterByte()** (7 connections) — `src/core/VideoCounter.cpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.updateGlueState()** (6 connections) — `src/core/Shifter.hpp`
- **.syncTtPaletteToSt()** (5 connections) — `src/core/Bus.hpp`
- **.wrShifter()** (5 connections) — `src/core/Bus.hpp`
- **Shifter::beginTtFrame()** (5 connections) — `src/core/Shifter.cpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (5 connections) — `CHANGELOG.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.beamPos()** (4 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (4 connections) — `src/core/Shifter.hpp`
- **Shifter::lineLenEnv()** (4 connections) — `src/core/Shifter.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 15 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (19 shared connections)
- [Community 169](Community_169.md) (19 shared connections)
- [Community 504](Community_504.md) (9 shared connections)
- [Community 62](Community_62.md) (9 shared connections)
- [Community 14](Community_14.md) (7 shared connections)
- [Community 197](Community_197.md) (5 shared connections)
- [Community 130](Community_130.md) (5 shared connections)
- [Community 396](Community_396.md) (4 shared connections)
- [Community 196](Community_196.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 357](Community_357.md) (3 shared connections)
- [Community 124](Community_124.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`
- `src/core/VideoCounter.cpp`

## Audit Trail

- EXTRACTED: 60 (35%)
- INFERRED: 113 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*