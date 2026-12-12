# Community 142

> 35 nodes

## Key Concepts

- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **.videoCounter()** (10 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.wrShifter()** (5 connections) — `src/core/Bus.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **Shifter::lineLenEnv()** (4 connections) — `src/core/Shifter.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (3 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (3 connections) — `src/core/Shifter.hpp`
- **A32 : l'état du compteur vidéo n'est plus écrit que par ses méthodes (2026-11-11)** (3 connections) — `CHANGELOG.md`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (3 connections) — `CHANGELOG.md`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.baseWritten()** (2 connections) — `src/core/Shifter.hpp`
- *... and 10 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (16 shared connections)
- [Community 242](Community_242.md) (12 shared connections)
- [Community 594](Community_594.md) (7 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 46](Community_46.md) (5 shared connections)
- [Community 130](Community_130.md) (5 shared connections)
- [Community 398](Community_398.md) (4 shared connections)
- [Community 396](Community_396.md) (4 shared connections)
- [Community 353](Community_353.md) (3 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 120](Community_120.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`

## Audit Trail

- EXTRACTED: 47 (38%)
- INFERRED: 76 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*