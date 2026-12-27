# Community 752

> 45 nodes

## Key Concepts

- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (15 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.videoCounter()** (9 connections) — `src/core/Shifter.hpp`
- **.finishFrame()** (8 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **.liveLineLength()** (5 connections) — `src/core/Shifter.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **Shifter::commitLinesBeforeBeam()** (4 connections) — `src/core/VideoCounter.cpp`
- **Shifter::lineLenEnv()** (4 connections) — `src/core/Shifter.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **Synchronisation CPU dans Vector Rally et Obsession** (4 connections) — `docs/LIBRETRO.md`
- *... and 20 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (14 shared connections)
- [Community 95](Community_95.md) (8 shared connections)
- [Community 396](Community_396.md) (7 shared connections)
- [Community 189](Community_189.md) (6 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 183](Community_183.md) (5 shared connections)
- [Community 222](Community_222.md) (5 shared connections)
- [Community 42](Community_42.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 130](Community_130.md) (5 shared connections)
- [Community 20](Community_20.md) (4 shared connections)
- [Community 627](Community_627.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/LIBRETRO.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`
- `src/core/VideoCounter.cpp`

## Audit Trail

- EXTRACTED: 66 (41%)
- INFERRED: 94 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*