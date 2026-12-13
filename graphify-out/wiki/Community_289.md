# Community 289

> 24 nodes

## Key Concepts

- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Écarts ouverts** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **P2 — Datation d'événements localisée** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.finishFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (5 connections) — `CHANGELOG.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.renderLineStart()** (4 connections) — `src/core/Shifter.hpp`
- **.timerBPosForLine()** (4 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (4 connections) — `src/core/Shifter.hpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.flushIrqUpdate()** (3 connections) — `src/io/Mfp.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.onTimerB()** (2 connections) — `src/core/Machine.hpp`
- **.runFrame()** (2 connections) — `src/core/Machine.hpp`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.read()** (2 connections) — `src/core/Shifter.hpp`
- **Faux positifs** (2 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 5](Community_5.md) (9 shared connections)
- [Community 46](Community_46.md) (5 shared connections)
- [Community 242](Community_242.md) (5 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 212](Community_212.md) (2 shared connections)
- [Community 272](Community_272.md) (2 shared connections)
- [Community 614](Community_614.md) (2 shared connections)
- [Community 697](Community_697.md) (2 shared connections)
- [Community 481](Community_481.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 31 (37%)
- INFERRED: 52 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*