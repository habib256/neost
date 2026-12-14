# Community 86

> 22 nodes

## Key Concepts

- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Écarts ouverts** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.liveLineLength()** (6 connections) — `src/core/Shifter.hpp`
- **.finishFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (5 connections) — `CHANGELOG.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.renderLineStart()** (4 connections) — `src/core/Shifter.hpp`
- **.timerBPosForLine()** (4 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (4 connections) — `src/core/Shifter.hpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.onTimerB()** (2 connections) — `src/core/Machine.hpp`
- **.runFrame()** (2 connections) — `src/core/Machine.hpp`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.read()** (2 connections) — `src/core/Shifter.hpp`
- **Faux positifs** (2 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 242](Community_242.md) (11 shared connections)
- [Community 5](Community_5.md) (10 shared connections)
- [Community 46](Community_46.md) (6 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 289](Community_289.md) (3 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 272](Community_272.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 264](Community_264.md) (2 shared connections)
- [Community 20](Community_20.md) (2 shared connections)
- [Community 155](Community_155.md) (1 shared connections)
- [Community 212](Community_212.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 32 (41%)
- INFERRED: 46 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*