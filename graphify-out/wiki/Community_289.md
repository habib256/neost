# Community 289

> 21 nodes

## Key Concepts

- **.write8()** (20 connections) — `src/core/Shifter.hpp`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Écarts ouverts** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.finishFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.renderLineStart()** (4 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (4 connections) — `src/core/Shifter.hpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.runFrame()** (2 connections) — `src/core/Machine.hpp`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.read()** (2 connections) — `src/core/Shifter.hpp`
- **.baseWritten()** (2 connections) — `src/core/Shifter.hpp`
- **hblShorten_** (2 connections) — `src/core/Shifter.hpp`
- **Faux positifs** (2 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 5](Community_5.md) (10 shared connections)
- [Community 242](Community_242.md) (6 shared connections)
- [Community 46](Community_46.md) (5 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 212](Community_212.md) (4 shared connections)
- [Community 9](Community_9.md) (3 shared connections)
- [Community 585](Community_585.md) (3 shared connections)
- [Community 614](Community_614.md) (3 shared connections)
- [Community 183](Community_183.md) (3 shared connections)
- [Community 272](Community_272.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 677](Community_677.md) (2 shared connections)

## Source Files

- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 29 (35%)
- INFERRED: 55 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*