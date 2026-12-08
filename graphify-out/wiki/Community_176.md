# Community 176

> 27 nodes

## Key Concepts

- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **P2 — Datation d'événements localisée** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.commitAnchor()** (5 connections) — `src/core/Shifter.hpp`
- **Shifter::commitScanline()** (5 connections) — `src/core/VideoCounter.cpp`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (5 connections) — `CHANGELOG.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.renderGlueFrame()** (4 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **.timerBPosForLine()** (4 connections) — `src/core/Shifter.hpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **.baseWritten()** (2 connections) — `src/core/Shifter.hpp`
- **hblShorten_** (2 connections) — `src/core/Shifter.hpp`
- *... and 2 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (17 shared connections)
- [Community 74](Community_74.md) (11 shared connections)
- [Community 88](Community_88.md) (7 shared connections)
- [Community 153](Community_153.md) (7 shared connections)
- [Community 396](Community_396.md) (6 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 191](Community_191.md) (4 shared connections)
- [Community 632](Community_632.md) (3 shared connections)
- [Community 399](Community_399.md) (3 shared connections)
- [Community 37](Community_37.md) (3 shared connections)
- [Community 154](Community_154.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`

## Audit Trail

- EXTRACTED: 40 (33%)
- INFERRED: 83 (67%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*