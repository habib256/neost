# Community 86

> 31 nodes

## Key Concepts

- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Écarts ouverts** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **.finishFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (5 connections) — `CHANGELOG.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.onHbl()** (4 connections) — `src/core/Machine.hpp`
- **.renderLineStart()** (4 connections) — `src/core/Shifter.hpp`
- **.timerBPosForLine()** (4 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (4 connections) — `src/core/Shifter.hpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **Audit de cartographie Hatari ↔ NeoST — tables du 2026-07-08 (archive)** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.onTimerB()** (2 connections) — `src/core/Machine.hpp`
- **.runFrame()** (2 connections) — `src/core/Machine.hpp`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- *... and 6 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (13 shared connections)
- [Community 46](Community_46.md) (8 shared connections)
- [Community 242](Community_242.md) (6 shared connections)
- [Community 396](Community_396.md) (6 shared connections)
- [Community 212](Community_212.md) (5 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 614](Community_614.md) (4 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 272](Community_272.md) (2 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 20](Community_20.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 44 (41%)
- INFERRED: 64 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*