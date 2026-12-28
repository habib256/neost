# Community 752

> 43 nodes

## Key Concepts

- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (15 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.videoCounter()** (9 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **Écarts ouverts** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.renderLineStart()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **.liveLineLength()** (5 connections) — `src/core/Shifter.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **Shifter::commitLinesBeforeBeam()** (4 connections) — `src/core/VideoCounter.cpp`
- **Shifter::lineLenEnv()** (4 connections) — `src/core/Shifter.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **7. CHANTIER RESTANT (plus de deadlock, mais EL scramble en jeu)** (4 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- *... and 18 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (21 shared connections)
- [Community 42](Community_42.md) (12 shared connections)
- [Community 396](Community_396.md) (7 shared connections)
- [Community 627](Community_627.md) (5 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 95](Community_95.md) (4 shared connections)
- [Community 778](Community_778.md) (4 shared connections)
- [Community 705](Community_705.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 423](Community_423.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/MOIRA_WINUAE_CONVERGENCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`
- `src/core/VideoCounter.cpp`

## Audit Trail

- EXTRACTED: 61 (40%)
- INFERRED: 91 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*